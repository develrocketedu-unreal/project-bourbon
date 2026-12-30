#include "BBMassMonsterDestroyObserver.h"

#include "Character/Monster/Mass/BBMassMonsterMoveFragment.h"
#include "Character/Monster/Mass/BBMassMonsterSpawnSubsystem.h"
#include "MassExecutionContext.h"

// 일반 몬스터 엔티티가 파괴될 때만 게임 스레드에서 실행한다.
UBBMassMonsterDestroyObserver::UBBMassMonsterDestroyObserver()
	: EntityQuery(*this)
{
	// 이동 프래그먼트만 교체하는 경우에는 액터를 회수하지 않는다.
	ObservedTypes.Add(FBBMassMonsterMoveFragment::StaticStruct());
	ObservedOperations = EMassObservedOperationFlags::DestroyEntity;
	bRequiresGameThreadExecution = true;
}

// 파괴 대상의 핸들을 읽고 같은 월드의 소환 기록을 변경할 수 있도록 등록한다.
void UBBMassMonsterDestroyObserver::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	EntityQuery.AddRequirement<FBBMassMonsterMoveFragment>(EMassFragmentAccess::ReadOnly);
	EntityQuery.AddSubsystemRequirement<UBBMassMonsterSpawnSubsystem>(EMassFragmentAccess::ReadWrite);
}

// 액터를 먼저 반환한 경우까지 포함해 파괴되는 엔티티를 청크 단위로 전달한다.
void UBBMassMonsterDestroyObserver::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	EntityQuery.ForEachEntityChunk(Context, [&EntityManager](FMassExecutionContext& Chunk)
	{
		if (UBBMassMonsterSpawnSubsystem* SpawnSubsystem = Chunk.GetMutableSubsystem<UBBMassMonsterSpawnSubsystem>())
			SpawnSubsystem->HandleEntitiesDestroyed(EntityManager, Chunk.GetEntities());
	});
}
