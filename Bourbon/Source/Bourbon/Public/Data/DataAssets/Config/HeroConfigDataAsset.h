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

	float GetDodgeDistance() const { return DodgeDistance; }
	float GetDodgeDuration() const { return DodgeDuration; }
	float GetDodgeStaminaCost() const { return DodgeStaminaCost; }
	float GetPerfectDodgeWindow() const { return PerfectDodgeWindow; }
	float GetPerfectDodgeCharge() const { return PerfectDodgeCharge; }

	float GetParryWindow() const { return ParryWindow; }
	float GetParryCharge() const { return ParryCharge; }

	float GetMaxUltimateCharge() const { return MaxUltimateCharge; }

private:
	UPROPERTY(EditDefaultsOnly, Category = "Abilities", meta = (Categories = "Input"))
	TMap<FGameplayTag, TSubclassOf<UGameplayAbility>> InputAbilityMap;

	UPROPERTY(EditDefaultsOnly, Category = "Dodge", meta = (ClampMin = "1.0", Units = "cm"))
	float DodgeDistance = 400.0f;
	UPROPERTY(EditDefaultsOnly, Category = "Dodge", meta = (ClampMin = "0.01", Units = "s"))
	float DodgeDuration = 0.2f;
	UPROPERTY(EditDefaultsOnly, Category = "Dodge", meta = (ClampMin = "0.0"))
	float DodgeStaminaCost = 0.0f;
	UPROPERTY(EditDefaultsOnly, Category = "Dodge", meta = (ClampMin = "0.0", Units = "s"))
	float PerfectDodgeWindow = 0.15f;
	UPROPERTY(EditDefaultsOnly, Category = "Dodge", meta = (ClampMin = "0.0"))
	float PerfectDodgeCharge = 10.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Parry", meta = (ClampMin = "0.001", Units = "s"))
	float ParryWindow = 0.12f;
	UPROPERTY(EditDefaultsOnly, Category = "Parry", meta = (ClampMin = "0.0"))
	float ParryCharge = 10.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Ultimate", meta = (ClampMin = "1.0"))
	float MaxUltimateCharge = 100.0f;
};
