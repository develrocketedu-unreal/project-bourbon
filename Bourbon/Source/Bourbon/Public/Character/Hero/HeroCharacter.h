#pragma once

#include "CoreMinimal.h"
#include "Character/CombatCharacter.h"
#include "Enums/GameEnum.h"
#include "GameplayTagContainer.h"
#include "HeroCharacter.generated.h"

class UHeroAttributeSet;

UCLASS(Abstract)
class BOURBON_API AHeroCharacter : public ACombatCharacter
{
	GENERATED_BODY()

public:
	AHeroCharacter();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void ApplyConfig(EHeroFormType HeroFormType);

	EHeroFormType GetCurrentHeroFormType() const { return CurrentHeroFormType; }

	const UHeroAttributeSet* GetHeroAttributeSet() const { return HeroAttributeSet; }

	int32 GetExperience() const { return Experience; }
	void AddExperience(int32 Amount);

	float GetStamina() const;
	float GetMaxStamina() const;
	bool CheckStaminaCost(const FGameplayTagContainer& AbilityTags, FGameplayTagContainer* OptionalRelevantTags) const;
	void ConsumeStamina(const FGameplayTagContainer& AbilityTags);

	void HandleMoveInput(const FVector& MoveDirection);
	void HandleAbilityInput(const FGameplayTag InputTag);

	const FVector& GetMoveInputDirection() const { return MoveInputDirection; }

private:
	void ApplyHeroConfigInfo(EHeroFormType HeroFormType, const FCombatConfigInfo& ConfigInfo);

	float GetStaminaCost(const FGameplayTagContainer& AbilityTags) const;
	void StartStaminaRecovery(float Delay);
	void RecoverStamina();

	bool CanMove() const;

	UPROPERTY(VisibleAnywhere, Category = "Hero|Attributes")
	TObjectPtr<UHeroAttributeSet> HeroAttributeSet;

	UPROPERTY(Transient)
	EHeroFormType CurrentHeroFormType = EHeroFormType::Chicken;

	UPROPERTY(Transient)
	int32 Experience = 0;

	TMap<FGameplayTag, FGameplayAbilitySpecHandle> AbilityHandleMap;

	FVector MoveInputDirection = FVector::ZeroVector;

	float StaminaRecoveryInterval = 0.0f;
	FTimerHandle StaminaRecoveryTimeEvent;
};
