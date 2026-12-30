#pragma once

#include "CoreMinimal.h"
#include "Combat/Abilities/Hero/HeroAbility.h"
#include "ParryAbility.generated.h"

UCLASS()
class BOURBON_API UParryAbility : public UHeroAbility
{
	GENERATED_BODY()

public:
	UParryAbility();

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle AbilitySpecHandle, const FGameplayAbilityActorInfo* AbilityActorInfo, const FGameplayTagContainer* SourceTagContainer = nullptr, const FGameplayTagContainer* TargetTagContainer = nullptr, FGameplayTagContainer* OptionalRelevantTagContainer = nullptr) const override;

protected:
	virtual float GetStaminaCost(const UHeroAttributeSet& Attributes) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle AbilitySpecHandle, const FGameplayAbilityActorInfo* AbilityActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData*) override;
	virtual void HandleWindowSuccess(const FGameplayEventData& EventData, const UHeroAttributeSet& Attributes) override;
	virtual void HandleWindowExpired() override;
};
