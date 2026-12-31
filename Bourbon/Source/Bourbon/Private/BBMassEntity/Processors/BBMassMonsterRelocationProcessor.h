#pragma once

#include "CoreMinimal.h"
#include "MassEntityQuery.h"
#include "MassProcessor.h"
#include "BBMassMonsterRelocationProcessor.generated.h"

// 플레이어에게서 멀어진 단순 추적 몬스터를 진행 방향 쪽으로 한 번 옮긴다.
UCLASS()
class UBBMassMonsterRelocationProcessor final : public UMassProcessor
{
	GENERATED_BODY()

public:
	// 일반 이동 목표를 계산하기 전에 게임 스레드에서 후보 위치를 검사한다.
	UBBMassMonsterRelocationProcessor();

protected:
	// 잠금이 없는 단순 추적 몬스터와 재배치 시 초기화할 이동 정보를 요청한다.
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;

	// 수평 거리 기준을 넘고 전방에 유효한 위치가 있을 때만 이동하고 잠근다.
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
	FMassEntityQuery EntityQuery;
};
