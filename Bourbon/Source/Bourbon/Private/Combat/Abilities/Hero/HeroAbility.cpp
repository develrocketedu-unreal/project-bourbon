#include "Combat/Abilities/Hero/HeroAbility.h"

#include "Character/Hero/HeroCharacter.h"

AHeroCharacter* UHeroAbility::GetHeroCharacter() const
{
	return Cast<AHeroCharacter>(GetAvatarActorFromActorInfo());
}

const UHeroConfigDataAsset* UHeroAbility::GetHeroConfigDataAsset() const
{
	const AHeroCharacter* HeroCharacter = GetHeroCharacter();

	return HeroCharacter ? HeroCharacter->GetCurrentConfigDataAsset() : nullptr;
}
