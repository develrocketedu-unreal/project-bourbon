#pragma once

#include "CoreMinimal.h"
#include "MassLODTrait.h"
#include "BBMassMonsterSimulationTrait.generated.h"

// 일반 몬스터의 시뮬레이션 등급과 갱신 주기를 Mass의 기본 Trait으로 구성한다.
UCLASS(Hidden)
class UBBMassMonsterSimulationTrait final : public UMassSimulationLODTrait
{
	GENERATED_BODY()

public:
	// 소환 설정에서 검증한 등급 기준과 갱신 주기를 템플릿 생성 전에 적용한다.
	void Configure(const FMassSimulationLODParameters& Settings, const FMassSimulationVariableTickParameters& Rates);
};
