#pragma once

#include "CoreMinimal.h"
#include "Data/DataAssets/Config/CombatConfigDataAsset.h"
#include "GameplayTagContainer.h"
#include "HeroConfigDataAsset.generated.h"

UCLASS(BlueprintType)
class BOURBON_API UHeroConfigDataAsset : public UCombatConfigDataAsset
{
	GENERATED_BODY()

public:
	const TMap<FGameplayTag, TSubclassOf<UGameplayAbility>>& GetInputAbilityMap() const { return InputAbilityMap; }

	float GetDodgeDistance() const { return Distance; }
	float GetDodgeDuration() const { return Duration; }
	float GetDodgeStaminaCost() const { return DodgeStaminaCost; }

private:
	UPROPERTY(EditDefaultsOnly, Category = "Abilities", meta = (Categories = "Input"))
	TMap<FGameplayTag, TSubclassOf<UGameplayAbility>> InputAbilityMap;

	UPROPERTY(EditDefaultsOnly, Category = "Dodge", meta = (ClampMin = "1.0", Units = "cm"))
	float Distance = 400.0f;
	UPROPERTY(EditDefaultsOnly, Category = "Dodge", meta = (ClampMin = "0.01", Units = "s"))
	float Duration = 0.2f;
	UPROPERTY(EditDefaultsOnly, Category = "Dodge", meta = (ClampMin = "0.0"))
	float DodgeStaminaCost = 0.0f;
};
