#pragma once

#include "CoreMinimal.h"
#include "Combat/Abilities/CombatAbility.h"
#include "HeroAbility.generated.h"

class AHeroCharacter;
class UHeroAttributeSet;
class UHeroConfigDataAsset;

UCLASS(Abstract)
class BOURBON_API UHeroAbility : public UCombatAbility
{
	GENERATED_BODY()

public:
	virtual bool CheckCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual void ApplyCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const override;

protected:
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const bool bReplicateEndAbility, const bool bWasCancelled) override;

	AHeroCharacter* GetHeroCharacter() const;
	const UHeroConfigDataAsset* GetCurrentHeroConfigDataAsset() const;
	virtual float GetStaminaCost(const UHeroAttributeSet& Attributes) const { return 0.0f; }

	void ConfigureDefensiveAbility(const FGameplayTag AbilityTag, const FGameplayTag StateTag);

	void OpenWindow(const FGameplayTag WindowTag, const FGameplayTag SuccessEventTag, const float Duration);

	virtual void HandleWindowSuccess(const FGameplayEventData& EventData, const UHeroAttributeSet& Attributes) {}
	virtual void HandleWindowExpired() {}

	void ChargeUltimate(float Amount) const;

private:
	void CloseWindow();
	bool IsWindowOpen() const;

	UFUNCTION()
	void OnWindowSuccess(FGameplayEventData EventData);

	UFUNCTION()
	void OnWindowExpired();

	FGameplayTag ActiveWindowTag;
};
