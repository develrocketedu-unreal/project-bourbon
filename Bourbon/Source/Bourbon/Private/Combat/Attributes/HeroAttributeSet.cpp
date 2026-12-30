#include "Combat/Attributes/HeroAttributeSet.h"

#include "AbilitySystemComponent.h"
#include "Data/DataAssets/Config/GameConfigDataAsset.h"
#include "Data/DataAssets/Config/HeroConfigDataAsset.h"

void UHeroAttributeSet::InitializeFromConfig(const UHeroConfigDataAsset& ConfigDataAsset, const UGameConfigDataAsset& GameConfig)
{
	SetExperiencePickupRange(ConfigDataAsset.GetExperiencePickupRange());

	SetMaxStamina(ConfigDataAsset.GetMaxStamina());
	SetStamina(GetMaxStamina());
	SetStaminaRecoveryDelay(ConfigDataAsset.GetStaminaRecoveryDelay());
	SetStaminaRecoveryPerSecond(ConfigDataAsset.GetStaminaRecoveryPerSecond());

	SetDodgeDistance(ConfigDataAsset.GetDodgeDistance());
	SetDodgeDuration(ConfigDataAsset.GetDodgeDuration());
	SetDodgeStaminaCost(ConfigDataAsset.GetDodgeStaminaCost());
	SetPerfectDodgeWindow(ConfigDataAsset.GetPerfectDodgeWindow());

	SetParryWindow(ConfigDataAsset.GetParryWindow());
	SetParryAngle(ConfigDataAsset.GetParryAngle());
	// Keep the duration fixed so distance upgrades also increase impact speed.
	const float BaseDistance = ConfigDataAsset.GetParryKnockbackDistance();
	SetParryKnockbackDistance(BaseDistance);
	SetParryKnockbackDuration(BaseDistance / GameConfig.GetBaseKnockbackSpeed());
	SetParryStaminaCost(ConfigDataAsset.GetParryStaminaCost());

	SetMaxUltimateCharge(ConfigDataAsset.GetMaxUltimateCharge());
	SetPerfectDodgeCharge(ConfigDataAsset.GetPerfectDodgeCharge());
	SetParryCharge(ConfigDataAsset.GetParryCharge());
}

void UHeroAttributeSet::PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const
{
	Super::PreAttributeBaseChange(Attribute, NewValue);

	ClampAttribute(Attribute, NewValue);
}

void UHeroAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	ClampAttribute(Attribute, NewValue);
}

const TMap<FGameplayAttribute, UHeroAttributeSet::FAttributeClampRule>& UHeroAttributeSet::GetClampRuleMap()
{
	static const TMap<FGameplayAttribute, FAttributeClampRule> ClampRuleMap =
	{
		{ GetExperiencePickupRangeAttribute(), { .MinValue = 0.0f, .MaxAttribute = {}} },

		{ GetStaminaAttribute(), { .MinValue = 0.0f, .MaxAttribute = GetMaxStaminaAttribute() } },
		{ GetMaxStaminaAttribute(), { .MinValue = 1.0f, .MaxAttribute = {}} },
		{ GetStaminaRecoveryDelayAttribute(), { .MinValue = 0.0f, .MaxAttribute = {}} },
		{ GetStaminaRecoveryPerSecondAttribute(), { .MinValue = 0.0f, .MaxAttribute = {}} },

		{ GetDodgeDistanceAttribute(), { .MinValue = 1.0f, .MaxAttribute = {}} },
		{ GetDodgeDurationAttribute(), { .MinValue = 0.01f, .MaxAttribute = {}} },
		{ GetDodgeStaminaCostAttribute(), { .MinValue = 0.0f, .MaxAttribute = {}} },
		{ GetPerfectDodgeWindowAttribute(), { .MinValue = 0.0f, .MaxAttribute = {}} },

		{ GetParryWindowAttribute(), { .MinValue = 0.001f, .MaxAttribute = {}} },
		{ GetParryAngleAttribute(), { .MinValue = 0.0f, .MaxAttribute = {}} },
		{ GetParryKnockbackDistanceAttribute(), { .MinValue = 0.0f, .MaxAttribute = {}} },
		{ GetParryKnockbackDurationAttribute(), { .MinValue = 0.0f, .MaxAttribute = {}} },
		{ GetParryStaminaCostAttribute(), { .MinValue = 0.0f, .MaxAttribute = {}} },

		{ GetUltimateChargeAttribute(), { .MinValue = 0.0f, .MaxAttribute = GetMaxUltimateChargeAttribute() } },
		{ GetMaxUltimateChargeAttribute(), { .MinValue = 1.0f, .MaxAttribute = {}} },
		{ GetPerfectDodgeChargeAttribute(), { .MinValue = 0.0f, .MaxAttribute = {}} },
		{ GetParryChargeAttribute(), { .MinValue = 0.0f, .MaxAttribute = {}} }
	};

	return ClampRuleMap;
}

void UHeroAttributeSet::ClampAttribute(const FGameplayAttribute& Attribute, float& NewValue) const
{
	const FAttributeClampRule* Rule = GetClampRuleMap().Find(Attribute);

	if (!Rule)
	{
		return;
	}

	NewValue = FMath::Max(NewValue, Rule->MinValue);

	if (Rule->MaxAttribute.IsValid())
	{
		NewValue = FMath::Min(NewValue, Rule->MaxAttribute.GetNumericValue(this));
	}
}

void UHeroAttributeSet::PostAttributeChange(const FGameplayAttribute& Attribute, const float OldValue, const float NewValue)
{
	Super::PostAttributeChange(Attribute, OldValue, NewValue);

	for (const auto& [ValueAttribute, Rule] : GetClampRuleMap())
	{
		if (Rule.MaxAttribute == Attribute && ValueAttribute.GetNumericValue(this) > NewValue)
		{
			GetOwningAbilitySystemComponentChecked()->SetNumericAttributeBase(ValueAttribute, NewValue);
		}
	}
}
