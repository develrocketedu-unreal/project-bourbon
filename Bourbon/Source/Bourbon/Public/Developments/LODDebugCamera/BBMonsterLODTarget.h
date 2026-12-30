#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "BBMonsterLODTarget.generated.h"

// 월드의 LOD 카메라가 구체적인 몬스터 클래스와 무관하게 관찰할 수 있는 액터다.
UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBBMonsterLODTarget : public UInterface
{
	GENERATED_BODY()
};

class BOURBON_API IBBMonsterLODTarget
{
	GENERATED_BODY()

public:
	// 숨겨진 상태에서도 시야 복귀를 판정할 수 있도록 월드 경계를 반환한다.
	virtual FBox GetMonsterLODBounds() const = 0;

	// 공용 카메라가 판정한 시야 상태에 맞춰 액터의 표시와 시뮬레이션을 갱신한다.
	virtual void ApplyCameraLOD(bool bOffscreen) = 0;
};
