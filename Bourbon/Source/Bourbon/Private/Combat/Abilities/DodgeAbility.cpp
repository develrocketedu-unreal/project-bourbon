#include "Combat/Abilities/DodgeAbility.h"

#include "Abilities/Tasks/AbilityTask_ApplyRootMotionConstantForce.h"
#include "Character/Hero/HeroCharacter.h"
#include "Combat/Tags/CombatGameplayTags.h"
#include "GameFramework/CharacterMovementComponent.h"

UDodgeAbility::UDodgeAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	SetAssetTags(FGameplayTagContainer(CombatGameplayTags::Ability_Dodge));
	ActivationOwnedTags.AddTag(CombatGameplayTags::State_Dodging);
	ActivationOwnedTags.AddTag(CombatGameplayTags::Block_Move);
	ActivationBlockedTags.AddTag(CombatGameplayTags::State_Dodging);
}

void UDodgeAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	const AHeroCharacter* Hero = Cast<AHeroCharacter>(ActorInfo->AvatarActor.Get());
	const UCharacterMovementComponent* Movement = Hero ? Hero->GetCharacterMovement() : nullptr;
	if (!Movement || !Movement->IsActive() || Movement->MovementMode == MOVE_None
		|| DodgeDuration <= 0.0f || DodgeDistance <= 0.0f || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	const FVector& InputDirection = Hero->GetMoveInputDirection();
	const FVector Direction = InputDirection.IsNearlyZero() ? Hero->GetActorForwardVector() : InputDirection;
	UAbilityTask_ApplyRootMotionConstantForce* DodgeTask = UAbilityTask_ApplyRootMotionConstantForce::ApplyRootMotionConstantForce(
		this, NAME_None, Direction, DodgeDistance / DodgeDuration, DodgeDuration, false, nullptr,
		ERootMotionFinishVelocityMode::SetVelocity, FVector::ZeroVector, 0.0f, true);
	DodgeTask->OnFinish.AddDynamic(this, &UDodgeAbility::K2_EndAbility);
	DodgeTask->ReadyForActivation();
}
