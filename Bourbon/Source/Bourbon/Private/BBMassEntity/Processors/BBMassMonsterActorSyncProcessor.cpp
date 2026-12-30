#include "BBMassEntity/Processors/BBMassMonsterActorSyncProcessor.h"

#include "BBMassEntity/Representation/BBMassMonsterBody.h"
#include "BBMassEntity/Data/Fragments/BBMassMonsterFragment.h"
#include "Mass/EntityFragments.h"
#include "MassActorSubsystem.h"
#include "MassCommonTypes.h"
#include "MassExecutionContext.h"
#include "MassRepresentationFragments.h"
#include "MassRepresentationTypes.h"

// 이동 결과와 이번 프레임의 표현 전환이 확정된 뒤 표시용 액터를 갱신한다.
UBBMassMonsterActorSyncProcessor::UBBMassMonsterActorSyncProcessor()
	: EntityQuery(*this)
{
	ExecutionFlags = static_cast<uint8>(EProcessorExecutionFlags::Client | EProcessorExecutionFlags::Standalone);
	bRequiresGameThreadExecution = true;
	ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::Representation;
	ExecutionOrder.ExecuteAfter.Add(UE::Mass::ProcessorGroupNames::Movement);
	ExecutionOrder.ExecuteAfter.Add(UE::Mass::ProcessorGroupNames::VisualizationProcessing);
}

// 시뮬레이션 갱신 주기와 무관하게 새로 할당된 액터도 매 프레임 확인한다.
void UBBMassMonsterActorSyncProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	EntityQuery.AddRequirement<FBBMassMonsterFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.AddRequirement<FMassRepresentationFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.AddRequirement<FMassActorFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddSubsystemRequirement<UMassActorSubsystem>(EMassFragmentAccess::ReadWrite);
	EntityQuery.RequireMutatingWorldAccess();
}

// Mass가 소유한 현재 액터에만 엔티티의 월드 트랜스폼을 적용한다.
void UBBMassMonsterActorSyncProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	EntityQuery.ForEachEntityChunk(Context, [](FMassExecutionContext& Chunk)
	{
		UMassActorSubsystem& ActorSubsystem = Chunk.GetMutableSubsystemChecked<UMassActorSubsystem>();
		const auto Monsters = Chunk.GetFragmentView<FBBMassMonsterFragment>();
		const auto Transforms = Chunk.GetFragmentView<FTransformFragment>();
		const auto Representations = Chunk.GetFragmentView<FMassRepresentationFragment>();
		const auto Actors = Chunk.GetMutableFragmentView<FMassActorFragment>();

		for (FMassExecutionContext::FEntityIterator EntityIt = Chunk.CreateEntityIterator(); EntityIt; ++EntityIt)
		{
			// 생성이나 제거가 진행 중이거나 메시 인스턴스로 전환된 엔티티는 건너뛴다.
			const FBBMassMonsterFragment& Monster = Monsters[EntityIt];
			const FMassRepresentationFragment& Representation = Representations[EntityIt];
			if (Monster.StatsId <= 0 || Monster.bPendingDespawn || Representation.bIsPendingDestruction) continue;
			if (!UE::Mass::Representation::IsValidActorRepresentation(Representation.CurrentRepresentation)) continue;
			if (Representation.ActorSpawnRequestHandle.IsValid() || Representation.IsWaitingForActorVisualReadiness()) continue;

			ABBMassMonsterBody* Body = Cast<ABBMassMonsterBody>(Actors[EntityIt].GetOwnedByMassMutable());
			if (!IsValid(Body) || Body->IsActorBeingDestroyed()) continue;

			// 변화가 없으면 역방향 매핑 조회와 컴포넌트 갱신을 모두 생략한다.
			const FTransform& TargetTransform = Transforms[EntityIt].GetTransform();
			if (!TargetTransform.IsValid() || Body->GetActorTransform().Equals(TargetTransform)) continue;

			// 표현 전환 중 다른 엔티티에 다시 배정된 액터를 이전 위치로 옮기지 않는다.
			if (ActorSubsystem.GetEntityHandleFromActor(TObjectKey<const AActor>(Body)) != Chunk.GetEntity(EntityIt)) continue;

			// 루트 캡슐과 엔티티의 기준점이 같으므로 메시의 상대 오프셋은 그대로 둔다.
			Body->SetActorTransform(TargetTransform, false, nullptr, ETeleportType::TeleportPhysics);
		}
	});
}
