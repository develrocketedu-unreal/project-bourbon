#pragma once

#include "CoreMinimal.h"
#include "MassEntityQuery.h"
#include "MassProcessor.h"
#include "BBMassMonsterRelocationUnlockProcessor.generated.h"

// 재배치 이후 비주얼 LOD가 활성화되면 다음 재배치를 허용한다.
UCLASS()
class UBBMassMonsterRelocationUnlockProcessor final : public UMassProcessor
{
	GENERATED_BODY()

public:
	// 비주얼 등급 갱신 후 이번 프레임에 새로 재배치하기 전에 실행한다.
	UBBMassMonsterRelocationUnlockProcessor();

protected:
	// 현재 행동과 무관하게 잠금 태그가 있는 몬스터의 비주얼 등급만 확인한다.
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;

	// 비주얼 등급이 활성화된 엔티티의 재배치 잠금만 해제한다.
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
	FMassEntityQuery EntityQuery;
};
