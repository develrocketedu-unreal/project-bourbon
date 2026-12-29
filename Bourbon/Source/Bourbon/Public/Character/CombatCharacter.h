#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "Character/BaseCharacter.h"
#include "GameplayAbilitySpecHandle.h"
#include "CombatCharacter.generated.h"

class UAbilitySystemComponent;
class UCombatConfigDataAsset;
class UGameplayAbility;

UCLASS(Abstract)
class BOURBON_API ACombatCharacter : public ABaseCharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	ACombatCharacter();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override { return AbilitySystemComponent; }

	virtual void BeginPlay() override;

protected:
	void ApplyCombatConfig(const UCombatConfigDataAsset& ConfigDataAsset);

	void ApplyMeshData(const UCombatConfigDataAsset& ConfigDataAsset);
	void ApplyMovementData(const UCombatConfigDataAsset& ConfigDataAsset) const;

	FGameplayAbilitySpecHandle RegisterConfigAbility(const TSubclassOf<UGameplayAbility> AbilityClass);

private:
	UPROPERTY(VisibleAnywhere, Category = "Combat|Abilities")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	TArray<FGameplayAbilitySpecHandle> ConfigAbilityHandleArray;
};
