#include "BBMassEntity/Processors/BBMassMonsterRelocationProcessor.h"

#include "BBMassEntity/Data/Fragments/BBMassMonsterMoveFragment.h"
#include "BBMassEntity/Data/Tags/BBMassMonsterStateTags.h"
#include "BBMassEntity/Processors/BBMassMonsterMovementProcessor.h"
#include "BBMassEntity/Systems/BBMassMonsterSpawnSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Mass/EntityFragments.h"
#include "MassCommandBuffer.h"
#include "MassCommonTypes.h"
#include "MassExecutionContext.h"
#include "MassMovementFragments.h"
#include "MassNavigationFragments.h"
#include "MassRepresentationProcessor.h"
#include "MassSimulationLOD.h"
#include "Steering/MassSteeringFragments.h"

// 일반 이동 목표를 계산하기 전에 게임 스레드에서 후보 위치를 검사한다.
UBBMassMonsterRelocationProcessor::UBBMassMonsterRelocationProcessor() : EntityQuery(*this)
{
	bRequiresGameThreadExecution = true;
	ExecutionFlags = static_cast<uint8>(EProcessorExecutionFlags::Standalone | EProcessorExecutionFlags::Server);
	ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::Tasks;
	ExecutionOrder.ExecuteAfter.Add(UE::Mass::ProcessorGroupNames::LOD);
	ExecutionOrder.ExecuteBefore.Add(UBBMassMonsterMovementProcessor::StaticClass()->GetFName());
}

// 잠금이 없는 단순 추적 몬스터와 재배치 시 초기화할 이동 정보를 요청한다.
void UBBMassMonsterRelocationProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	EntityQuery.AddTagRequirement<FBBMassMonsterChaseTag>(EMassFragmentPresence::All);
	EntityQuery.AddTagRequirement<FBBMassMonsterRelocationLockTag>(EMassFragmentPresence::None);
	EntityQuery.AddTagRequirement<FBBMassMonsterStandTag>(EMassFragmentPresence::None);
	EntityQuery.AddTagRequirement<FBBMassMonsterPlacementTag>(EMassFragmentPresence::None);
	EntityQuery.AddTagRequirement<FBBMassMonsterAttackTag>(EMassFragmentPresence::None);
	// 표현이 없어 잠금을 풀 수 없는 데이터 전용 엔티티만 제외하고, 등급과 계산 방식은 제한하지 않는다.
	EntityQuery.AddTagRequirement<FMassVisualizationProcessorTag>(EMassFragmentPresence::All);
	EntityQuery.AddSubsystemRequirement<UBBMassMonsterSpawnSubsystem>(EMassFragmentAccess::ReadOnly);
	EntityQuery.AddRequirement<FBBMassMonsterFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.AddRequirement<FBBMassMonsterMoveFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.AddRequirement<FBBMassMonsterCollisionFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FMassMoveTargetFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FMassVelocityFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FMassDesiredMovementFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FMassForceFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FMassSteeringFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FMassGhostLocationFragment>(EMassFragmentAccess::ReadWrite);

	// 목표를 갱신하는 프레임에만 옮겨 이전 위치로 돌아가거나 추적이 끊기지 않게 한다.
	EntityQuery.AddChunkRequirement<FMassSimulationVariableTickChunkFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.SetChunkFilter(&FMassSimulationVariableTickChunkFragment::ShouldTickChunkThisFrame);
}

// 수평 거리 기준을 넘고 전방에 유효한 위치가 있을 때만 이동하고 잠근다.
void UBBMassMonsterRelocationProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	const UWorld* World = GetWorld();
	if (!World || World->IsNetMode(NM_Client)) return;
	const APawn* Player = UGameplayStatics::GetPlayerPawn(World, 0);
	if (!IsValid(Player)) return;

	// 멈춰 있을 때도 거리 규칙을 적용할 수 있도록 플레이어가 보는 방향을 대신 사용한다.
	const FVector Center = Player->GetActorLocation();
	const FVector Facing = Player->GetActorForwardVector().GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	const FVector Forward = Player->GetVelocity().GetSafeNormal2D(UE_SMALL_NUMBER, Facing);
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(MassMonsterRelocation), false, Player);
	EntityQuery.ForEachEntityChunk(Context, [World, Center, Forward, &Query](FMassExecutionContext& Chunk)
	{
		const auto& Spawns = Chunk.GetSubsystemChecked<UBBMassMonsterSpawnSubsystem>();
		const auto Monsters = Chunk.GetFragmentView<FBBMassMonsterFragment>();
		const auto Moves = Chunk.GetFragmentView<FBBMassMonsterMoveFragment>();
		const auto Collisions = Chunk.GetFragmentView<FBBMassMonsterCollisionFragment>();
		const auto Transforms = Chunk.GetMutableFragmentView<FTransformFragment>();
		const auto Targets = Chunk.GetMutableFragmentView<FMassMoveTargetFragment>();
		const auto Velocities = Chunk.GetMutableFragmentView<FMassVelocityFragment>();
		const auto DesiredMoves = Chunk.GetMutableFragmentView<FMassDesiredMovementFragment>();
		const auto Forces = Chunk.GetMutableFragmentView<FMassForceFragment>();
		const auto Steering = Chunk.GetMutableFragmentView<FMassSteeringFragment>();
		const auto Ghosts = Chunk.GetMutableFragmentView<FMassGhostLocationFragment>();

		for (FMassExecutionContext::FEntityIterator It = Chunk.CreateEntityIterator(); It; ++It)
		{
			const FBBMassMonsterFragment& Monster = Monsters[It];
			const FBBMassMonsterMoveFragment& Move = Moves[It];
			if (Monster.bPendingDespawn || Monster.CurrentHealth <= 0.0f || Move.MoveSpeed <= 0.0f || Move.RelocationDistance <= 0.0f)
				continue;

			// 높이 차이와 카메라 상태는 거리 판정에 포함하지 않는다.
			const FTransform& Current = Transforms[It].GetTransform();
			if (FVector::DistSquared2D(Current.GetLocation(), Center) < FMath::Square(double(Move.RelocationDistance)))
				continue;
			FTransform Destination;
			if (!Spawns.TryFindRelocationTransform(Move, Collisions[It], Current.GetScale3D(), Center, Forward, Query, Destination))
				continue;

			// 엔티티와 전투 정보는 보존하고 이전 위치의 조향, 속도 및 정지 회피 기준을 지운다.
			Transforms[It].SetTransform(Destination);
			Velocities[It].Value = FVector::ZeroVector;
			DesiredMoves[It].DesiredVelocity = FVector::ZeroVector;
			DesiredMoves[It].DesiredFacing = Destination.GetRotation();
			Forces[It].Value = FVector::ZeroVector;
			Steering[It].Reset();
			Ghosts[It] = FMassGhostLocationFragment();
			Ghosts[It].Location = Destination.GetLocation();

			// 같은 틱의 이동 프로세서가 새 위치에서 추적 목표를 다시 계산한다.
			FMassMoveTargetFragment& Target = Targets[It];
			Target.Center = Destination.GetLocation();
			Target.bSteeringFallingBehind = false;
			Target.CreateNewAction(EMassMovementAction::Move, *World);
			Chunk.Defer().AddTag<FBBMassMonsterRelocationLockTag>(Chunk.GetEntity(It));
		}
	});
}
