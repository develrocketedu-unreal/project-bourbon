#include "Combat/Abilities/Hero/DodgeAbility.h"

#include "Abilities/Tasks/AbilityTask_ApplyRootMotionConstantForce.h"
#include "Character/Hero/HeroCharacter.h"
#include "Combat/Tags/CombatGameplayTags.h"
#include "Data/DataAssets/Config/HeroConfigDataAsset.h"

UDodgeAbility::UDodgeAbility()
{
	SetAssetTags(FGameplayTagContainer(CombatGameplayTags::Ability_Dodge));

	ActivationOwnedTags.AddTag(CombatGameplayTags::State_Dodging);
	ActivationOwnedTags.AddTag(CombatGameplayTags::Block_Move);
	ActivationBlockedTags.AddTag(CombatGameplayTags::State_Dodging);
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
	const UHeroConfigDataAsset* ConfigDataAsset = GetHeroConfigDataAsset();

	if (!HeroCharacter || !ConfigDataAsset)
	{
		EndAbility(AbilitySpecHandle, AbilityActorInfo, ActivationInfo, true, true);

		return;
	}

	const float Duration = ConfigDataAsset->GetDodgeDuration();
	const float Distance = ConfigDataAsset->GetDodgeDistance();

	if (!CommitAbility(AbilitySpecHandle, AbilityActorInfo, ActivationInfo))
	{
		EndAbility(AbilitySpecHandle, AbilityActorInfo, ActivationInfo, true, true);

		return;
	}

	StartDodge(GetDodgeDirection(*HeroCharacter), Distance, Duration);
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
