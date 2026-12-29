#include "Combat/Abilities/Hero/HeroAbility.h"

#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "AbilitySystemComponent.h"
#include "Character/Hero/HeroCharacter.h"
#include "Combat/Attributes/HeroAttributeSet.h"
#include "Combat/Tags/CombatGameplayTags.h"

void UHeroAbility::ConfigureDefensiveAbility(const FGameplayTag AbilityTag, const FGameplayTag StateTag)
{
	SetAssetTags(FGameplayTagContainer(AbilityTag));

	ActivationOwnedTags.AddTag(StateTag);
	ActivationOwnedTags.AddTag(CombatGameplayTags::Block_Move);
	ActivationBlockedTags.AddTag(CombatGameplayTags::State_Dodging);
	ActivationBlockedTags.AddTag(CombatGameplayTags::State_Parrying);
}

void UHeroAbility::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const bool bReplicateEndAbility, const bool bWasCancelled)
{
	CloseWindow();

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

AHeroCharacter* UHeroAbility::GetHeroCharacter() const
{
	return Cast<AHeroCharacter>(GetAvatarActorFromActorInfo());
}

const UHeroConfigDataAsset* UHeroAbility::GetHeroConfigDataAsset() const
{
	const AHeroCharacter* HeroCharacter = GetHeroCharacter();

	return HeroCharacter ? HeroCharacter->GetCurrentConfigDataAsset() : nullptr;
}

void UHeroAbility::OpenWindow(const FGameplayTag WindowTag, const FGameplayTag SuccessEventTag, const float Duration)
{
	if (Duration <= 0.0f)
	{
		return;
	}

	// Listen for every successful hit response while the window is open.
	UAbilityTask_WaitGameplayEvent* EventTask = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, SuccessEventTag, nullptr, false, true);
	EventTask->EventReceived.AddDynamic(this, &UHeroAbility::OnWindowSuccess);
	EventTask->ReadyForActivation();

	ActiveWindowTag = WindowTag;
	GetAbilitySystemComponentFromActorInfo()->AddLooseGameplayTag(ActiveWindowTag);

	UAbilityTask_WaitDelay* WindowTask = UAbilityTask_WaitDelay::WaitDelay(this, Duration);

	WindowTask->OnFinish.AddDynamic(this, &UHeroAbility::OnWindowExpired);
	WindowTask->ReadyForActivation();
}

void UHeroAbility::CloseWindow()
{
	if (!ActiveWindowTag.IsValid())
	{
		return;
	}

	UAbilitySystemComponent* AbilitySystem = GetAbilitySystemComponentFromActorInfo();

	if (AbilitySystem && AbilitySystem->HasMatchingGameplayTag(ActiveWindowTag))
	{
		AbilitySystem->RemoveLooseGameplayTag(ActiveWindowTag);
	}

	ActiveWindowTag = FGameplayTag();
}

bool UHeroAbility::IsWindowOpen() const
{
	const UAbilitySystemComponent* AbilitySystem = GetAbilitySystemComponentFromActorInfo();

	return ActiveWindowTag.IsValid() && AbilitySystem && AbilitySystem->HasMatchingGameplayTag(ActiveWindowTag);
}

// ReSharper disable once CppPassValueParameterByConstReference
void UHeroAbility::OnWindowSuccess(FGameplayEventData EventData)
{
	if (!IsWindowOpen())
	{
		return;
	}

	if (const UHeroConfigDataAsset* ConfigDataAsset = GetHeroConfigDataAsset())
	{
		HandleWindowSuccess(EventData, *ConfigDataAsset);
	}
}

void UHeroAbility::OnWindowExpired()
{
	CloseWindow();
	HandleWindowExpired();
}

void UHeroAbility::ChargeUltimate(const float Amount, const float MaxUltimateCharge) const
{
	UAbilitySystemComponent* AbilitySystem = GetAbilitySystemComponentFromActorInfo();

	if (!AbilitySystem || !FMath::IsFinite(Amount) || Amount <= 0.0f || !FMath::IsFinite(MaxUltimateCharge) || MaxUltimateCharge < 1.0f)
	{
		return;
	}

	const FGameplayAttribute GameplayAttribute = UHeroAttributeSet::GetUltimateChargeAttribute();
	const float CurrentCharge = AbilitySystem->GetNumericAttributeBase(GameplayAttribute);

	AbilitySystem->SetNumericAttributeBase(GameplayAttribute, FMath::Min(CurrentCharge + Amount, MaxUltimateCharge));
}
