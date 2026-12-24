#pragma once

#include "CoreMinimal.h"
#include "WidgetEnums.generated.h"

UENUM(BlueprintType)
enum class EWidgetPriorityType : uint8
{
	Backmost,
	Back,
	Middle,
	Fore,
	Foremost
};
