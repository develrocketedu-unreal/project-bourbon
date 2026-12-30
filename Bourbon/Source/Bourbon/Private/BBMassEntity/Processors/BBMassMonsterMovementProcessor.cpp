// Fill out your copyright notice in the Description page of Project Settings.


#include "BBMassEntity/Processors/BBMassMonsterMovementProcessor.h"

#include "MassCommonTypes.h"
#include "MassRepresentationTypes.h"
#include "MassSimulationLOD.h"
#include "BBMassEntity/Data/Fragments/BBMassMonsterCollisionFragment.h"
#include "BBMassEntity/Data/Fragments/BBMassMonsterFragment.h"
#include "BBMassEntity/Data/Fragments/BBMassMonsterMoveFragment.h"
#include "Kismet/GameplayStatics.h"
#include "Mass/EntityFragments.h"
#include "Utilities/KzLog.h"
#include "MassExecutionContext.h"
#include "GameFramework/Pawn.h"

UBBMassMonsterMovementProcessor::UBBMassMonsterMovementProcessor(): EntityQuery(*this)
{
	// 플레이어 조회와 월드 충돌 검사를 게임 스레드에서 수행한다.
	bRequiresGameThreadExecution = true;

	ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::Movement;
	ExecutionOrder.ExecuteAfter.Add(UE::Mass::ProcessorGroupNames::LOD);
	ExecutionOrder.ExecuteBefore.Add(UE::Mass::ProcessorGroupNames::VisualizationProcessing);
}

void UBBMassMonsterMovementProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FBBMassMonsterFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.AddRequirement<FBBMassMonsterMoveFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FBBMassMonsterCollisionFragment>(EMassFragmentAccess::ReadOnly);

	// 엔티티별로 누적된 이동 시간을 가져온다.
	EntityQuery.AddRequirement<FMassSimulationVariableTickFragment>(EMassFragmentAccess::ReadOnly);

	// 이번 프레임에 갱신할 청크만 처리한다.
	EntityQuery.AddChunkRequirement<FMassSimulationVariableTickChunkFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.SetChunkFilter(&FMassSimulationVariableTickChunkFragment::ShouldTickChunkThisFrame);
}

void UBBMassMonsterMovementProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
	if (!IsValid(PlayerPawn))
	{
		KzLog::LogWarning(TEXT("Can't Found PlayerPawn"));
		return;
	}
	const FVector PlayerLocation=PlayerPawn->GetActorLocation();
	EntityQuery.ForEachEntityChunk(Context,[PlayerLocation](FMassExecutionContext& Chunk)
	{
		const auto Monsters=Chunk.GetFragmentView<FBBMassMonsterFragment>();
		const auto Moves = Chunk.GetMutableFragmentView<FBBMassMonsterMoveFragment>();
		const auto Transforms = Chunk.GetMutableFragmentView<FTransformFragment>();
		const auto VariableTicks = Chunk.GetFragmentView<FMassSimulationVariableTickFragment>();
		
		for (FMassExecutionContext::FEntityIterator EntityIterator=Chunk.CreateEntityIterator();EntityIterator;++EntityIterator)
		{
			const FBBMassMonsterFragment& Monster = Monsters[EntityIterator];
			FBBMassMonsterMoveFragment& Move=Moves[EntityIterator];
			 FTransform& Transform = Transforms[EntityIterator].GetMutableTransform();

            // 이전 이동 결과가 남지 않도록 수평 속도를 초기화한다.
            Move.Velocity.X = 0.0;
            Move.Velocity.Y = 0.0;

            // 사망하거나 회수 대기 중인 몬스터는 이동하지 않는다.
            if (Monster.CurrentHealth <= 0.0f || Monster.bPendingDespawn)
                continue;

            // Simulation LOD에 따라 누적된 시간을 사용한다.
            const float DeltaTime = VariableTicks[EntityIterator].DeltaTime;

            if (!FMath::IsFinite(DeltaTime) || DeltaTime <= 0.0f)
                continue;

            if (Move.MoveSpeed <= 0.0f) continue;

            // 플레이어까지의 수평 거리를 계산한다.
            const FVector MonsterLocation = Transform.GetLocation();

            FVector ToPlayer = PlayerLocation - MonsterLocation;
            ToPlayer.Z = 0.0;

            const double Distance = ToPlayer.Size();

            // 플레이어와 위치가 겹치면 기존 정면 방향을 활용한다.
            const FVector Forward = Transform.GetUnitAxis(EAxis::X).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
            const FVector Direction = ToPlayer.GetSafeNormal2D(UE_SMALL_NUMBER, Forward);

            // 목표 정지 거리와 현재 거리의 차이를 구한다.
            const double DistanceError = Distance - Move.StopDistance;
            const double MaxStep = Move.MoveSpeed * DeltaTime;

            // 초기 동작 확인용 정지 허용 범위다.
            const double StopDistanceTolerance = FMath::Min(10.0, static_cast<double>(Move.StopDistance));

            // 목표 거리 근처에서는 반복적인 전진과 후퇴를 방지한다.
            if (FMath::Abs(DistanceError) <= StopDistanceTolerance)
                continue;

            // 이동 속도를 초과하지 않도록 이동량을 제한한다.
            const FVector Step = Direction * FMath::Clamp(DistanceError, -MaxStep, MaxStep);

            // 엔티티의 위치와 회전을 갱신한다.
            Transform.SetLocation(MonsterLocation + Step);
            Transform.SetRotation(Direction.ToOrientationQuat());

            // 이번 갱신에서 이동한 거리를 기준으로 속도를 기록한다.
            Move.Velocity.X = Step.X / DeltaTime;
            Move.Velocity.Y = Step.Y / DeltaTime;
		}
	});
}
