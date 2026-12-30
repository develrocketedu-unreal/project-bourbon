#pragma once

#include "CoreMinimal.h"
#include "Combat/Abilities/Hero/HeroAbility.h"
#include "DodgeAbility.generated.h"

UCLASS()
class BOURBON_API UDodgeAbility : public UHeroAbility
{
	GENERATED_BODY()

public:
	UDodgeAbility();

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle AbilitySpecHandle, const FGameplayAbilityActorInfo* AbilityActorInfo, const FGameplayTagContainer* SourceTagContainer = nullptr, const FGameplayTagContainer* TargetTagContainer = nullptr, FGameplayTagContainer* OptionalRelevantTagContainer = nullptr) const override;

protected:
	virtual float GetStaminaCost(const UHeroAttributeSet& Attributes) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle AbilitySpecHandle, const FGameplayAbilityActorInfo* AbilityActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData*) override;
	virtual void HandleWindowSuccess(const FGameplayEventData& EventData, const UHeroAttributeSet& Attributes) override;

private:
	static FVector GetDodgeDirection(const AHeroCharacter& HeroCharacter);
	void StartDodge(const FVector& Direction, const float Distance, const float Duration);
};
