#pragma once

#include "CoreMinimal.h"
#include "Movement/MassMovementTrait.h"
#include "BBMassMonsterMovementTrait.generated.h"

// 에셋에 별도 Movement 설정이 없을 때 스탯 속도에 맞춘 엔진 이동을 제공한다.
UCLASS(Hidden)
class UBBMassMonsterMovementTrait final : public UMassMovementTrait
{
	GENERATED_BODY()

public:
	// 하나의 템플릿을 공유하는 모든 스탯 행이 요청한 속도까지 이동할 수 있게 한다.
	void Configure(float MaxMonsterSpeed)
	{
		Movement.MaxSpeed = FMath::Max(Movement.MaxSpeed, MaxMonsterSpeed);
	}
};
