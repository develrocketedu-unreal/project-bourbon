#pragma once

#include "CoreMinimal.h"
#include "GameEnum.generated.h"

UENUM(BlueprintType)
enum class EHeroFormType : uint8
{
	Chicken,
	Tyranno
};

UENUM()
enum class ECombatHitType : uint8
{
	None,
	Hit,
	Dodge,
	PerfectDodge,
	Parry
};

UENUM(BlueprintType)
enum class EDropItemType : uint8
{
	Experience
};
