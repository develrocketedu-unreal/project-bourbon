#include "UserInterface/ViewModels/Battle/BattleViewModel.h"

#include "Abilities/GameplayAbility.h"
#include "AbilitySystemComponent.h"
#include "Combat/Attributes/HeroAttributeSet.h"
#include "Combat/Tags/CombatGameplayTags.h"
#include "Data/DataAssets/Config/HeroConfigDataAsset.h"
#include "Utilities/GameInstanceUtility.h"
#include "Utilities/KzLog.h"

bool UBattleViewModel::TryInitialize(UAbilitySystemComponent& InAbilitySystemComponent)
{
	const UHeroConfigDataAsset* HeroConfigDataAsset = GameInstanceUtility::GetHeroConfigDataAsset(InAbilitySystemComponent.GetWorld());

	if (!HeroConfigDataAsset)
	{
		return false;
	}

	const UHeroAttributeSet* AttributeSet = InAbilitySystemComponent.GetSet<UHeroAttributeSet>();

	if (!AttributeSet)
	{
		KzLog::LogError(FString::Printf(TEXT("Cannot initialize BattleViewModel. HeroAttributeSet is missing on %s."), *InAbilitySystemComponent.GetPathName()));

		return false;
	}

	UE_MVVM_SET_PROPERTY_VALUE(StaminaColor, HeroConfigDataAsset->GetStaminaColor());

	LowStaminaColor = HeroConfigDataAsset->GetLowStaminaColor();
	StaminaFlashDuration = HeroConfigDataAsset->GetStaminaFlashDuration();
	DefaultUltimateColor = HeroConfigDataAsset->GetUltimateColor();
	FullUltimateColor = HeroConfigDataAsset->GetFullUltimateColor();

	Stamina = AttributeSet->GetStamina();
	MaxStamina = AttributeSet->GetMaxStamina();
	UltimateCharge = AttributeSet->GetUltimateCharge();
	MaxUltimateCharge = AttributeSet->GetMaxUltimateCharge();

	InAbilitySystemComponent.AbilityFailedCallbacks.AddUObject(this, &ThisClass::OnAbilityFailed);
	InAbilitySystemComponent.GetGameplayAttributeValueChangeDelegate(UHeroAttributeSet::GetStaminaAttribute()).AddUObject(this, &ThisClass::OnStaminaChanged, &Stamina);
	InAbilitySystemComponent.GetGameplayAttributeValueChangeDelegate(UHeroAttributeSet::GetMaxStaminaAttribute()).AddUObject(this, &ThisClass::OnStaminaChanged, &MaxStamina);

	InAbilitySystemComponent.GetGameplayAttributeValueChangeDelegate(UHeroAttributeSet::GetUltimateChargeAttribute()).AddUObject(this, &ThisClass::OnUltimateChargeChanged, &UltimateCharge);
	InAbilitySystemComponent.GetGameplayAttributeValueChangeDelegate(UHeroAttributeSet::GetMaxUltimateChargeAttribute()).AddUObject(this, &ThisClass::OnUltimateChargeChanged, &MaxUltimateCharge);

	RefreshStamina();
	RefreshUltimateCharge();

	return true;
}

void UBattleViewModel::Deinitialize(UAbilitySystemComponent& InAbilitySystemComponent) const
{
	InAbilitySystemComponent.AbilityFailedCallbacks.RemoveAll(this);
	InAbilitySystemComponent.GetGameplayAttributeValueChangeDelegate(UHeroAttributeSet::GetStaminaAttribute()).RemoveAll(this);
	InAbilitySystemComponent.GetGameplayAttributeValueChangeDelegate(UHeroAttributeSet::GetMaxStaminaAttribute()).RemoveAll(this);

	InAbilitySystemComponent.GetGameplayAttributeValueChangeDelegate(UHeroAttributeSet::GetUltimateChargeAttribute()).RemoveAll(this);
	InAbilitySystemComponent.GetGameplayAttributeValueChangeDelegate(UHeroAttributeSet::GetMaxUltimateChargeAttribute()).RemoveAll(this);
}

// ReSharper disable once CppMemberFunctionMayBeConst
void UBattleViewModel::OnAbilityFailed(const UGameplayAbility* Ability, const FGameplayTagContainer& FailureTagContainer)
{
	if (!Ability || !FailureTagContainer.HasTagExact(CombatGameplayTags::Ability_Failure_InsufficientStamina))
	{
		return;
	}

	const FGameplayTagContainer& AbilityTags = Ability->GetAssetTags();

	if (AbilityTags.HasTagExact(CombatGameplayTags::Ability_Dodge) || AbilityTags.HasTagExact(CombatGameplayTags::Ability_Parry))
	{
		OnInsufficientStamina.Broadcast(LowStaminaColor, StaminaFlashDuration);
	}
}

void UBattleViewModel::OnStaminaChanged(const FOnAttributeChangeData& ChangeData, float* Value)
{
	*Value = ChangeData.NewValue;

	RefreshStamina();
}

void UBattleViewModel::OnUltimateChargeChanged(const FOnAttributeChangeData& ChangeData, float* Value)
{
	*Value = ChangeData.NewValue;

	RefreshUltimateCharge();
}

FText UBattleViewModel::FormatGauge(const float Value, const float Maximum)
{
	return FText::FromString(FString::Printf(TEXT("%d / %d"), FMath::FloorToInt(Value), FMath::FloorToInt(Maximum)));
}

void UBattleViewModel::RefreshStamina()
{
	if (MaxStamina <= 0.0f)
	{
		return;
	}

	UE_MVVM_SET_PROPERTY_VALUE(StaminaPercent, FMath::GetRangePct(0.0f, MaxStamina, Stamina));
	UE_MVVM_SET_PROPERTY_VALUE(StaminaText, FormatGauge(Stamina, MaxStamina));
}

void UBattleViewModel::RefreshUltimateCharge()
{
	if (MaxUltimateCharge <= 0.0f)
	{
		return;
	}

	UE_MVVM_SET_PROPERTY_VALUE(UltimatePercent, FMath::GetRangePct(0.0f, MaxUltimateCharge, UltimateCharge));
	UE_MVVM_SET_PROPERTY_VALUE(UltimateText, FormatGauge(UltimateCharge, MaxUltimateCharge));
	UE_MVVM_SET_PROPERTY_VALUE(UltimateColor, UltimateCharge >= MaxUltimateCharge ? FullUltimateColor : DefaultUltimateColor);
}
