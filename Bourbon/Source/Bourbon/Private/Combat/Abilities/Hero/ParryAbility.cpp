#include "Combat/Abilities/Hero/ParryAbility.h"

#include "Character/GameAnimInstance.h"
#include "Combat/Attributes/HeroAttributeSet.h"
#include "Combat/Tags/CombatGameplayTags.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Utilities/KzLog.h"

UParryAbility::UParryAbility()
{
	ConfigureDefensiveAbility(CombatGameplayTags::Ability_Parry, CombatGameplayTags::State_Parrying);
}

bool UParryAbility::CanActivateAbility(const FGameplayAbilitySpecHandle AbilitySpecHandle, const FGameplayAbilityActorInfo* AbilityActorInfo, const FGameplayTagContainer* SourceTagContainer, const FGameplayTagContainer* TargetTagContainer, FGameplayTagContainer* OptionalRelevantTagContainer) const
{
	if (!Super::CanActivateAbility(AbilitySpecHandle, AbilityActorInfo, SourceTagContainer, TargetTagContainer, OptionalRelevantTagContainer))
	{
		return false;
	}

	return IsMovementEnabled(AbilityActorInfo);
}

void UParryAbility::ActivateAbility(const FGameplayAbilitySpecHandle AbilitySpecHandle, const FGameplayAbilityActorInfo* AbilityActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData*)
{
	const UHeroAttributeSet* Attributes = GetHeroAttributeSet();
	UCharacterMovementComponent* Movement = Cast<UCharacterMovementComponent>(AbilityActorInfo->MovementComponent.Get());

	if (!Attributes || !Movement)
	{
		if (!Movement)
		{
			KzLog::LogError(TEXT("Cannot parry. CharacterMovementComponent is unavailable."));
		}

		EndAbility(AbilitySpecHandle, AbilityActorInfo, ActivationInfo, true, true);

		return;
	}

	const float ParryWindow = Attributes->GetParryWindow();

	if (!CommitAbility(AbilitySpecHandle, AbilityActorInfo, ActivationInfo))
	{
		EndAbility(AbilitySpecHandle, AbilityActorInfo, ActivationInfo, true, true);

		return;
	}

	SetCanBeCanceled(false);

	// Discard movement input queued earlier in the same frame.
	Movement->ConsumeInputVector();
	Movement->StopMovementImmediately();

	if (UGameAnimInstance* AnimInstance = Cast<UGameAnimInstance>(AbilityActorInfo->GetAnimInstance()))
	{
		AnimInstance->OnParryStarted();
	}

	OpenWindow(CombatGameplayTags::State_ParryWindow, CombatGameplayTags::Event_Parry_Success, ParryWindow);
}

void UParryAbility::HandleWindowExpired()
{
	K2_EndAbility();
}

void UParryAbility::HandleWindowSuccess(const FGameplayEventData& EventData, const UHeroAttributeSet& Attributes)
{
	ChargeUltimate(Attributes.GetParryCharge());

	KzLog::LogInfo(TEXT("Parry success - Target=%s, Attacker=%s, AttackPower=%.2f"), *GetNameSafe(EventData.Target.Get()), *GetNameSafe(EventData.Instigator.Get()), EventData.EventMagnitude);
}
