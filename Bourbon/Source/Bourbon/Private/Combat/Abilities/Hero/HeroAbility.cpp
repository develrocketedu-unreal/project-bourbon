#include "Combat/Abilities/Hero/HeroAbility.h"

#include "Character/Hero/HeroCharacter.h"
#include "Data/DataAssets/ConfigRegistryDataAsset.h"

AHeroCharacter* UHeroAbility::GetHeroCharacter() const
{
	return Cast<AHeroCharacter>(GetAvatarActorFromActorInfo());
}

const UHeroConfigDataAsset* UHeroAbility::GetHeroConfigDataAsset() const
{
	const UConfigRegistryDataAsset* Registry = GetConfigRegistryDataAsset();

	return Registry ? Registry->GetHeroConfigDataAsset() : nullptr;
}
