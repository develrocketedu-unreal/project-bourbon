#pragma once

#include "CoreMinimal.h"
#include "GameEnum.generated.h"

UENUM()
enum class ECombatHitType : uint8
{
	None,
	Hit,
	Dodge,
	PerfectDodge,
	Parry
};
