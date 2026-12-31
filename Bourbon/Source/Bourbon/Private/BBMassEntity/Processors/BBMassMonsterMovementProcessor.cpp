#include "BBMassEntity/Processors/BBMassMonsterMovementProcessor.h"

#include "BBMassEntity/Data/Fragments/BBMassMonsterFragment.h"
#include "BBMassEntity/Data/Fragments/BBMassMonsterMoveFragment.h"
#include "BBMassEntity/Data/Tags/BBMassMonsterStateTags.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Mass/EntityFragments.h"
#include "MassCommandBuffer.h"
#include "MassCommonTypes.h"
#include "MassExecutionContext.h"
#include "MassLODFragments.h"
#include "MassMovementFragments.h"
#include "MassNavigationFragments.h"
#include "MassSimulationLOD.h"

namespace
{
	// 추적과 정지 사이에서만 행동 태그를 교체하고 재배치 잠금은 그대로 유지한다.
	void SetMovementAction(FMassExecutionContext& Chunk, FMassEntityHandle Entity, FMassMoveTargetFragment& Target, EMassMovementAction Action, const UWorld& World)
	{
		// 같은 액션을 유지할 때는 정지 기준점을 보존하고 태그 확인도 생략한다.
		if (Target.GetCurrentAction() == Action && Target.GetCurrentActionID() != 0)
			return;

		// 청크 순회가 끝난 뒤 아키타입을 바꾸도록 명령 버퍼에 예약한다.
		const bool bChasing = Chunk.DoesArchetypeHaveTag<FBBMassMonsterChaseTag>();
		if (bChasing && Action != EMassMovementAction::Move)
			Chunk.Defer().SwapTags<FBBMassMonsterChaseTag, FBBMassMonsterStandTag>(Entity);
		else if (!bChasing && Action == EMassMovementAction::Move)
			Chunk.Defer().SwapTags<FBBMassMonsterStandTag, FBBMassMonsterChaseTag>(Entity);

		Target.CreateNewAction(Action, World);
	}
}

// 시뮬레이션 LOD 판정과 내장 조향 사이에 실행한다.
UBBMassMonsterMovementProcessor::UBBMassMonsterMovementProcessor() : EntityQuery(*this)
{
	// 서버와 싱글 플레이에서만 플레이어를 조회하고 이동 액션을 발행한다.
	bRequiresGameThreadExecution = true;
	ExecutionFlags = static_cast<uint8>(EProcessorExecutionFlags::Standalone | EProcessorExecutionFlags::Server);
	// 내장 SteerToMoveTarget은 Tasks 그룹이 끝나면 이번 프레임의 목표를 읽는다.
	ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::Tasks;
	ExecutionOrder.ExecuteAfter.Add(UE::Mass::ProcessorGroupNames::LOD);
}

// 몬스터의 상태와 내장 이동 목표를 요청한다.
void UBBMassMonsterMovementProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	// 잠금 중에도 추적과 정지는 갱신하되 자리 배치와 공격의 이동 목표는 건드리지 않는다.
	EntityQuery.AddTagRequirement<FBBMassMonsterChaseTag>(EMassFragmentPresence::Any);
	EntityQuery.AddTagRequirement<FBBMassMonsterStandTag>(EMassFragmentPresence::Any);
	EntityQuery.AddTagRequirement<FBBMassMonsterPlacementTag>(EMassFragmentPresence::None);
	EntityQuery.AddTagRequirement<FBBMassMonsterAttackTag>(EMassFragmentPresence::None);
	EntityQuery.AddRequirement<FBBMassMonsterFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.AddRequirement<FBBMassMonsterMoveFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.AddRequirement<FMassMoveTargetFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FMassDesiredMovementFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddConstSharedRequirement<FMassMovementParameters>();
	EntityQuery.AddTagRequirement<FMassOffLODTag>(EMassFragmentPresence::Optional);

	// 목표를 갱신할 때만 가변 틱을 적용한다. 속도와 위치의 적분 주기는 엔진이 결정한다.
	EntityQuery.AddRequirement<FMassSimulationVariableTickFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.AddChunkRequirement<FMassSimulationVariableTickChunkFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.SetChunkFilter(&FMassSimulationVariableTickChunkFragment::ShouldTickChunkThisFrame);
}

// 플레이어와의 수평 거리에 따라 추적과 정지를 전환한다.
void UBBMassMonsterMovementProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	const UWorld* World = GetWorld();
	if (!World || World->IsNetMode(NM_Client)) return;

	const APawn* Player = UGameplayStatics::GetPlayerPawn(World, 0);
	const bool bHasPlayer = IsValid(Player);
	const FVector PlayerLocation = bHasPlayer ? Player->GetActorLocation() : FVector::ZeroVector;

	EntityQuery.ForEachEntityChunk(Context, [World, bHasPlayer, PlayerLocation](FMassExecutionContext& Chunk)
	{
		// 엔진의 Off 이동 쿼리와 같은 태그를 사용해 LOD 전환 중에도 목표 처리 방식을 맞춘다.
		const bool bOffLOD = Chunk.DoesArchetypeHaveTag<FMassOffLODTag>();
		const float MaxSpeed = Chunk.GetConstSharedFragment<FMassMovementParameters>().MaxSpeed;
		const auto Monsters = Chunk.GetFragmentView<FBBMassMonsterFragment>();
		const auto Moves = Chunk.GetFragmentView<FBBMassMonsterMoveFragment>();
		const auto Transforms = Chunk.GetFragmentView<FTransformFragment>();
		const auto Ticks = Chunk.GetFragmentView<FMassSimulationVariableTickFragment>();
		const auto Targets = Chunk.GetMutableFragmentView<FMassMoveTargetFragment>();
		const auto DesiredMoves = Chunk.GetMutableFragmentView<FMassDesiredMovementFragment>();

		for (FMassExecutionContext::FEntityIterator It = Chunk.CreateEntityIterator(); It; ++It)
		{
			const FBBMassMonsterFragment& Monster = Monsters[It];
			const FBBMassMonsterMoveFragment& Move = Moves[It];
			const FTransform& Transform = Transforms[It].GetTransform();
			const FVector Location = Transform.GetLocation();
			FMassMoveTargetFragment& Target = Targets[It];
			FVector& DesiredVelocity = DesiredMoves[It].DesiredVelocity;
			const float Speed = FMath::Min(Move.MoveSpeed, MaxSpeed);

			// 추적할 수 없을 때는 정지 회피로도 움직이지 않도록 이전 목표와 관성을 지운다.
			if (!bHasPlayer || Monster.bPendingDespawn || Monster.CurrentHealth <= 0.0f || Speed <= 0.0f)
			{
				SetMovementAction(Chunk, Chunk.GetEntity(It), Target, EMassMovementAction::Animate, *World);
				Target.Center = Location;
				Target.DistanceToGoal = 0.0f;
				Target.DesiredSpeed.Set(0.0f);
				DesiredVelocity = FVector::ZeroVector;
				continue;
			}

			// 캡슐 높이가 다른 플레이어를 따라가도 소환된 바닥 높이는 유지한다.
			FVector ToPlayer = PlayerLocation - Location;
			ToPlayer.Z = 0.0;
			const double Distance = ToPlayer.Size();
			const double Remaining = Distance - Move.StopDistance;
			const bool bStanding = Target.GetCurrentAction() == EMassMovementAction::Stand;
			const double Tolerance = bStanding ? 2.0 * Move.ArrivalTolerance : Move.ArrivalTolerance;
			Target.Forward = Distance > UE_SMALL_NUMBER ? ToPlayer / Distance : Transform.GetUnitAxis(EAxis::X).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
			Target.DesiredSpeed.Set(Speed);
			Target.IntentAtGoal = EMassMovementAction::Stand;
			Target.SlackRadius = Move.ArrivalTolerance;

			// 정지 시작 위치를 유지해야 내장 정지 회피가 이웃에게 자리를 양보할 수 있다.
			if (Remaining <= Tolerance)
			{
				if (!bStanding || bOffLOD)
				{
					Target.Center = Location;
					DesiredVelocity = FVector::ZeroVector;
				}
				SetMovementAction(Chunk, Chunk.GetEntity(It), Target, EMassMovementAction::Stand, *World);
				Target.DistanceToGoal = 0.0f;
				continue;
			}

			SetMovementAction(Chunk, Chunk.GetEntity(It), Target, EMassMovementAction::Move, *World);
			Target.DistanceToGoal = static_cast<float>(Remaining);
			double TargetDistance = Remaining;
			if (bOffLOD)
			{
				// Off는 엔진이 Center로 즉시 옮기므로 누적 시간에 도달 가능한 지점까지만 지정한다.
				const float Elapsed = Ticks[It].DeltaTime;
				TargetDistance = FMath::IsFinite(Elapsed) && Elapsed > 0.0f ? FMath::Min(Remaining, double(Speed) * Elapsed) : 0.0;
				DesiredVelocity = FVector::ZeroVector;
			}
			Target.Center = Location + Target.Forward * TargetDistance;
		}
	});
}
