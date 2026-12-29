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
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const bool bReplicateEndAbility, const bool bWasCancelled) override;

	AHeroCharacter* GetHeroCharacter() const;
	const UHeroConfigDataAsset* GetHeroConfigDataAsset() const;

	void ConfigureDefensiveAbility(const FGameplayTag AbilityTag, const FGameplayTag StateTag);

	void OpenWindow(const FGameplayTag WindowTag, const FGameplayTag SuccessEventTag, const float Duration);

	virtual void HandleWindowSuccess(const FGameplayEventData& EventData, const UHeroConfigDataAsset& ConfigDataAsset) {}
	virtual void HandleWindowExpired() {}

	void ChargeUltimate(float Amount, float MaxUltimateCharge) const;

private:
	void CloseWindow();
	bool IsWindowOpen() const;

	UFUNCTION()
	void OnWindowSuccess(FGameplayEventData EventData);

	UFUNCTION()
	void OnWindowExpired();

	FGameplayTag ActiveWindowTag;
};
