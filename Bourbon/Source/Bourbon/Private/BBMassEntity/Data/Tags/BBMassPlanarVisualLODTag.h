#pragma once

#include "CoreMinimal.h"
#include "Mass/EntityElementTypes.h"
#include "BBMassPlanarVisualLODTag.generated.h"

// 수평 거리로 시각 등급을 결정하는 엔티티와 해당 설정의 공유 계산기를 식별한다.
USTRUCT()
struct FBBMassPlanarVisualLODTag : public FMassTag
{
	GENERATED_BODY()
};
