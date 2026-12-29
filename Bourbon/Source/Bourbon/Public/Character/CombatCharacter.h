#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "Character/BaseCharacter.h"
#include "GameplayAbilitySpecHandle.h"
#include "CombatCharacter.generated.h"

class UAbilitySystemComponent;
class UGameplayAbility;

UCLASS(Abstract)
class BOURBON_API ACombatCharacter : public ABaseCharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	ACombatCharacter();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override { return AbilitySystemComponent; }

protected:
	virtual void BeginPlay() override;

	FGameplayAbilitySpecHandle GrantAbility(TSubclassOf<UGameplayAbility> AbilityClass);

private:
	UPROPERTY(VisibleAnywhere, Category = "Combat|Abilities")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|Abilities")
	TArray<TSubclassOf<UGameplayAbility>> CombatAbilityArray;
};
