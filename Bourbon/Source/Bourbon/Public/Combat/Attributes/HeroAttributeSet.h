#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "AttributeSet.h"
#include "HeroAttributeSet.generated.h"

class UGameConfigDataAsset;
class UHeroConfigDataAsset;

UCLASS()
class BOURBON_API UHeroAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	void InitializeFromConfig(const UHeroConfigDataAsset& ConfigDataAsset, const UGameConfigDataAsset& GameConfig);

	virtual void PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostAttributeChange(const FGameplayAttribute& Attribute, const float OldValue, const float NewValue) override;

	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UHeroAttributeSet, ExperiencePickupRange)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(ExperiencePickupRange)

	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UHeroAttributeSet, Stamina)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(Stamina)

	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UHeroAttributeSet, MaxStamina)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(MaxStamina)

	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UHeroAttributeSet, StaminaRecoveryDelay)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(StaminaRecoveryDelay)

	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UHeroAttributeSet, StaminaRecoveryPerSecond)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(StaminaRecoveryPerSecond)

	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UHeroAttributeSet, DodgeStaminaCost)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(DodgeStaminaCost)

	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UHeroAttributeSet, ParryStaminaCost)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(ParryStaminaCost)

	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UHeroAttributeSet, DodgeDistance)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(DodgeDistance)

	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UHeroAttributeSet, DodgeDuration)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(DodgeDuration)

	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UHeroAttributeSet, PerfectDodgeWindow)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PerfectDodgeWindow)

	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UHeroAttributeSet, ParryWindow)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(ParryWindow)

	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UHeroAttributeSet, ParryAngle)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(ParryAngle)

	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UHeroAttributeSet, ParryKnockbackDistance)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(ParryKnockbackDistance)

	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UHeroAttributeSet, ParryKnockbackDuration)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(ParryKnockbackDuration)

	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UHeroAttributeSet, UltimateCharge)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(UltimateCharge)

	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UHeroAttributeSet, MaxUltimateCharge)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(MaxUltimateCharge)

	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UHeroAttributeSet, PerfectDodgeCharge)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PerfectDodgeCharge)

	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UHeroAttributeSet, ParryCharge)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(ParryCharge)

private:
	UPROPERTY()
	FGameplayAttributeData ExperiencePickupRange;

	UPROPERTY()
	FGameplayAttributeData Stamina;
	UPROPERTY()
	FGameplayAttributeData MaxStamina;
	UPROPERTY()
	FGameplayAttributeData StaminaRecoveryDelay;
	UPROPERTY()
	FGameplayAttributeData StaminaRecoveryPerSecond;
	UPROPERTY()
	FGameplayAttributeData DodgeStaminaCost;
	UPROPERTY()
	FGameplayAttributeData ParryStaminaCost;

	UPROPERTY()
	FGameplayAttributeData DodgeDistance;
	UPROPERTY()
	FGameplayAttributeData DodgeDuration;
	UPROPERTY()
	FGameplayAttributeData PerfectDodgeWindow;

	UPROPERTY()
	FGameplayAttributeData ParryWindow;
	UPROPERTY()
	FGameplayAttributeData ParryAngle;
	UPROPERTY()
	FGameplayAttributeData ParryKnockbackDistance;
	UPROPERTY()
	FGameplayAttributeData ParryKnockbackDuration;

	UPROPERTY()
	FGameplayAttributeData UltimateCharge;
	UPROPERTY()
	FGameplayAttributeData MaxUltimateCharge;
	UPROPERTY()
	FGameplayAttributeData PerfectDodgeCharge;
	UPROPERTY()
	FGameplayAttributeData ParryCharge;

	GAMEPLAYATTRIBUTE_VALUE_SETTER(ExperiencePickupRange)

	GAMEPLAYATTRIBUTE_VALUE_SETTER(MaxStamina)
	GAMEPLAYATTRIBUTE_VALUE_SETTER(Stamina)
	GAMEPLAYATTRIBUTE_VALUE_SETTER(StaminaRecoveryDelay)
	GAMEPLAYATTRIBUTE_VALUE_SETTER(StaminaRecoveryPerSecond)

	GAMEPLAYATTRIBUTE_VALUE_SETTER(DodgeDistance)
	GAMEPLAYATTRIBUTE_VALUE_SETTER(DodgeDuration)
	GAMEPLAYATTRIBUTE_VALUE_SETTER(DodgeStaminaCost)
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PerfectDodgeWindow)

	GAMEPLAYATTRIBUTE_VALUE_SETTER(ParryWindow)
	GAMEPLAYATTRIBUTE_VALUE_SETTER(ParryAngle)
	GAMEPLAYATTRIBUTE_VALUE_SETTER(ParryKnockbackDistance)
	GAMEPLAYATTRIBUTE_VALUE_SETTER(ParryKnockbackDuration)
	GAMEPLAYATTRIBUTE_VALUE_SETTER(ParryStaminaCost)

	GAMEPLAYATTRIBUTE_VALUE_SETTER(MaxUltimateCharge)
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PerfectDodgeCharge)
	GAMEPLAYATTRIBUTE_VALUE_SETTER(ParryCharge)

	struct FAttributeClampRule
	{
		float MinValue;
		FGameplayAttribute MaxAttribute;
	};

	static const TMap<FGameplayAttribute, FAttributeClampRule>& GetClampRuleMap();
	void ClampAttribute(const FGameplayAttribute& Attribute, float& NewValue) const;
};
