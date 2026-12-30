#pragma once

#include "CoreMinimal.h"
#include "MassProcessor.h"
#include "MassEntityQuery.h"
#include "BBMassMonsterMovementProcessor.generated.h"

// 플레이어 추적 목표만 갱신하고 조향, 회피, 회전 및 위치 적용은 Mass에 맡긴다.
UCLASS()
class UBBMassMonsterMovementProcessor : public UMassProcessor
{
	GENERATED_BODY()

public:
	// 시뮬레이션 LOD 판정과 내장 조향 사이에 실행한다.
	UBBMassMonsterMovementProcessor();

protected:
	// 몬스터의 상태와 내장 이동 목표를 요청한다.
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;

	// 플레이어와의 수평 거리에 따라 추적과 정지를 전환한다.
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
	FMassEntityQuery EntityQuery;
};
