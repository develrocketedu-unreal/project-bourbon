#pragma once

#include "CoreMinimal.h"
#include "Combat/Abilities/CombatAbility.h"
#include "HeroAbility.generated.h"

class AHeroCharacter;
class UHeroConfigDataAsset;

UCLASS(Abstract)
class BOURBON_API UHeroAbility : public UCombatAbility
{
	GENERATED_BODY()

protected:
	AHeroCharacter* GetHeroCharacter() const;

	const UHeroConfigDataAsset* GetHeroConfigDataAsset() const;
};
