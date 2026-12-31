#include "BBMassEntity/Processors/BBMassMonsterRelocationUnlockProcessor.h"

#include "BBMassEntity/Data/Tags/BBMassMonsterStateTags.h"
#include "BBMassEntity/Processors/BBMassMonsterRelocationProcessor.h"
#include "MassCommandBuffer.h"
#include "MassCommonTypes.h"
#include "MassExecutionContext.h"
#include "MassLODFragments.h"
#include "MassRepresentationFragments.h"

// 비주얼 등급 갱신 후 이번 프레임에 새로 재배치하기 전에 실행한다.
UBBMassMonsterRelocationUnlockProcessor::UBBMassMonsterRelocationUnlockProcessor() : EntityQuery(*this)
{
	ExecutionFlags = static_cast<uint8>(EProcessorExecutionFlags::Standalone | EProcessorExecutionFlags::Server);
	ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::Tasks;
	ExecutionOrder.ExecuteAfter.Add(UE::Mass::ProcessorGroupNames::LOD);
	ExecutionOrder.ExecuteBefore.Add(UBBMassMonsterRelocationProcessor::StaticClass()->GetFName());
}

// 현재 행동과 무관하게 잠금 태그가 있는 몬스터의 비주얼 등급만 확인한다.
void UBBMassMonsterRelocationUnlockProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	EntityQuery.AddTagRequirement<FBBMassMonsterRelocationLockTag>(EMassFragmentPresence::All);
	EntityQuery.AddRequirement<FMassRepresentationLODFragment>(EMassFragmentAccess::ReadOnly);
	// 비주얼 갱신을 건너뛴 청크는 이전 위치의 등급이 남아 있을 수 있다.
	EntityQuery.AddChunkRequirement<FMassVisualizationChunkFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.SetChunkFilter(&FMassVisualizationChunkFragment::ShouldUpdateVisualizationForChunk);
}

// 비주얼 등급이 활성화된 엔티티의 재배치 잠금만 해제한다.
void UBBMassMonsterRelocationUnlockProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	EntityQuery.ForEachEntityChunk(Context, [](FMassExecutionContext& Chunk)
	{
		const auto VisualLODs = Chunk.GetFragmentView<FMassRepresentationLODFragment>();
		for (FMassExecutionContext::FEntityIterator It = Chunk.CreateEntityIterator(); It; ++It)
		{
			// 초기화 전의 Max와 Off는 잠금을 유지한 채 계속 추적한다.
			const EMassLOD::Type LOD = VisualLODs[It].LOD.GetValue();
			if (LOD == EMassLOD::High || LOD == EMassLOD::Medium || LOD == EMassLOD::Low)
				Chunk.Defer().RemoveTag<FBBMassMonsterRelocationLockTag>(Chunk.GetEntity(It));
		}
	});
}
