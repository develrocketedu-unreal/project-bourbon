#pragma once

#include "CoreMinimal.h"
#include "MassEntityQuery.h"
#include "MassObserverProcessor.h"
#include "BBMassMonsterDestroyObserver.generated.h"

// 매 프레임 전체 목록을 순회하지 않고 제거되는 몬스터만 소환 서브시스템에 전달한다.
UCLASS()
class UBBMassMonsterDestroyObserver final : public UMassObserverProcessor
{
	GENERATED_BODY()

public:
	// 일반 몬스터 엔티티가 파괴될 때만 게임 스레드에서 실행한다.
	UBBMassMonsterDestroyObserver();

protected:
	// 제거 대상과 소환 서브시스템에 필요한 접근 권한을 등록한다.
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;

	// 엔티티가 사라지기 전에 이번에 제거될 핸들을 전달한다.
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
	FMassEntityQuery EntityQuery;
};
