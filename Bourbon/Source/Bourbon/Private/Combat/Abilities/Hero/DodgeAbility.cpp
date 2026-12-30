#include "Combat/Abilities/Hero/DodgeAbility.h"

#include "Abilities/Tasks/AbilityTask_ApplyRootMotionConstantForce.h"
#include "Character/GameAnimInstance.h"
#include "Character/Hero/HeroCharacter.h"
#include "Combat/Attributes/HeroAttributeSet.h"
#include "Combat/Tags/CombatGameplayTags.h"
#include "Utilities/KzLog.h"

UDodgeAbility::UDodgeAbility()
{
	ConfigureDefensiveAbility(CombatGameplayTags::Ability_Dodge, CombatGameplayTags::State_Dodging);
}

bool UDodgeAbility::CanActivateAbility(const FGameplayAbilitySpecHandle AbilitySpecHandle, const FGameplayAbilityActorInfo* AbilityActorInfo, const FGameplayTagContainer* SourceTagContainer, const FGameplayTagContainer* TargetTagContainer, FGameplayTagContainer* OptionalRelevantTagContainer) const
{
	if (!Super::CanActivateAbility(AbilitySpecHandle, AbilityActorInfo, SourceTagContainer, TargetTagContainer, OptionalRelevantTagContainer))
	{
		return false;
	}

	return IsMovementEnabled(AbilityActorInfo);
}

void UDodgeAbility::ActivateAbility(const FGameplayAbilitySpecHandle AbilitySpecHandle, const FGameplayAbilityActorInfo* AbilityActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData*)
{
	const AHeroCharacter* HeroCharacter = GetHeroCharacter();
	const UHeroAttributeSet* Attributes = HeroCharacter ? HeroCharacter->GetHeroAttributeSet() : nullptr;

	if (!Attributes)
	{
		KzLog::LogError(TEXT("Cannot dodge. HeroCharacter or HeroAttributeSet is missing."));

		EndAbility(AbilitySpecHandle, AbilityActorInfo, ActivationInfo, true, true);

		return;
	}

	const float Distance = Attributes->GetDodgeDistance();
	const float Duration = Attributes->GetDodgeDuration();
	const float PerfectDodgeWindow = Attributes->GetPerfectDodgeWindow();

	if (!CommitAbility(AbilitySpecHandle, AbilityActorInfo, ActivationInfo))
	{
		EndAbility(AbilitySpecHandle, AbilityActorInfo, ActivationInfo, true, true);

		return;
	}

	if (UGameAnimInstance* AnimInstance = Cast<UGameAnimInstance>(AbilityActorInfo->GetAnimInstance()))
	{
		AnimInstance->OnDodgeStarted();
	}

	OpenWindow(CombatGameplayTags::State_PerfectDodgeWindow, CombatGameplayTags::Event_Dodge_Perfect, FMath::Min(PerfectDodgeWindow, Duration));
	StartDodge(GetDodgeDirection(*HeroCharacter), Distance, Duration);
}

void UDodgeAbility::HandleWindowSuccess(const FGameplayEventData& EventData, const UHeroAttributeSet& Attributes)
{
	CloseWindow();
	ChargeUltimate(Attributes.GetPerfectDodgeCharge());

	KzLog::LogInfo(TEXT("Perfect dodge - Target=%s, Attacker=%s, AttackPower=%.2f"), *GetNameSafe(EventData.Target.Get()), *GetNameSafe(EventData.Instigator.Get()), EventData.EventMagnitude);
}

FVector UDodgeAbility::GetDodgeDirection(const AHeroCharacter& HeroCharacter)
{
	const FVector& InputDirection = HeroCharacter.GetMoveInputDirection();

	return InputDirection.IsNearlyZero() ? HeroCharacter.GetActorForwardVector() : InputDirection;
}

void UDodgeAbility::StartDodge(const FVector& Direction, const float Distance, const float Duration)
{
	UAbilityTask_ApplyRootMotionConstantForce* DodgeTask = UAbilityTask_ApplyRootMotionConstantForce::ApplyRootMotionConstantForce( this, NAME_None, Direction, Distance / Duration, Duration, false, nullptr, ERootMotionFinishVelocityMode::SetVelocity, FVector::ZeroVector, 0.0f, true);

	DodgeTask->OnFinish.AddDynamic(this, &UDodgeAbility::K2_EndAbility);
	DodgeTask->ReadyForActivation();
}
