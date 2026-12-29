#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "DodgeAbility.generated.h"

UCLASS()
class BOURBON_API UDodgeAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UDodgeAbility();

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

private:
	UPROPERTY(EditDefaultsOnly, Category = "Dodge", meta = (ClampMin = "1.0", Units = "cm"))
	float DodgeDistance = 400.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Dodge", meta = (ClampMin = "0.01", Units = "s"))
	float DodgeDuration = 0.2f;
};
