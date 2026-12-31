#pragma once

#include "CoreMinimal.h"
#include "Mass/EntityElementTypes.h"
#include "BBMassMonsterStateTags.generated.h"

// 행동 태그는 한 번에 하나만 사용한다. 단순 추적 중에만 거리 기준 재배치를 허용한다.
USTRUCT()
struct BOURBON_API FBBMassMonsterChaseTag : public FMassTag
{
	GENERATED_BODY()
};

// 정지 거리에 도달했거나 현재 추적할 수 없는 몬스터다.
USTRUCT()
struct BOURBON_API FBBMassMonsterStandTag : public FMassTag
{
	GENERATED_BODY()
};

// 자리를 찾아 이동할 때는 단순 추적이 이동 목표를 덮어쓰지 않는다.
USTRUCT()
struct BOURBON_API FBBMassMonsterPlacementTag : public FMassTag
{
	GENERATED_BODY()
};

// 공격 동작 중에는 추적과 재배치를 중단한다.
USTRUCT()
struct BOURBON_API FBBMassMonsterAttackTag : public FMassTag
{
	GENERATED_BODY()
};

// 행동과 별개로 유지하며 재배치 후 비주얼 LOD가 활성화될 때까지 다음 재배치만 막는다.
USTRUCT()
struct BOURBON_API FBBMassMonsterRelocationLockTag : public FMassTag
{
	GENERATED_BODY()
};
