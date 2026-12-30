#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "Character/BaseCharacter.h"
#include "GameplayAbilitySpecHandle.h"
#include "CombatCharacter.generated.h"

class UAbilitySystemComponent;
class UCombatAttributeSet;
class UCombatConfigDataAsset;
class UGameplayAbility;
struct FCombatConfigInfo;

UCLASS(Abstract)
class BOURBON_API ACombatCharacter : public ABaseCharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	ACombatCharacter();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override { return AbilitySystemComponent; }

	virtual void BeginPlay() override;

protected:
	void InitializeCombatAttributes(const UCombatConfigDataAsset& ConfigDataAsset) const;
	void ApplyCombatForm(const FCombatConfigInfo& ConfigInfo);

	void ApplyMeshData(const FCombatConfigInfo& ConfigInfo);
	void ApplyMovementData(const FCombatConfigInfo& ConfigInfo) const;

	FGameplayAbilitySpecHandle RegisterConfigAbility(const TSubclassOf<UGameplayAbility> AbilityClass);

private:
	UPROPERTY(VisibleAnywhere, Category = "Combat|Abilities")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, Category = "Combat|Attributes")
	TObjectPtr<UCombatAttributeSet> CombatAttributeSet;

	TArray<FGameplayAbilitySpecHandle> ConfigAbilityHandleArray;
};
