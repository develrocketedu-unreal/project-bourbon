#pragma once

#include "CoreMinimal.h"
#include "Steering/MassSteeringTrait.h"
#include "BBMassMonsterSteeringTrait.generated.h"

// 기본 조향에서 몬스터별 행의 이동 속도를 유지한다.
UCLASS(Hidden)
class UBBMassMonsterSteeringTrait final : public UMassSteeringTrait
{
	GENERATED_BODY()

public:
	// 먼 목표를 따라잡으려고 느린 몬스터까지 공유 최고 속도로 가속하는 동작을 끈다.
	UBBMassMonsterSteeringTrait()
	{
		MovingSteering.bAllowSpeedVariance = false;
	}
};
