#include "Combat/Abilities/CombatAbility.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "Utilities/GameInstanceUtility.h"

UCombatAbility::UCombatAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
}

const UConfigRegistryDataAsset* UCombatAbility::GetConfigRegistryDataAsset() const
{
	const UWorld* World = GetWorld();

	return World ? GameInstanceUtility::GetConfigRegistryDataAsset(World) : nullptr;
}

bool UCombatAbility::IsMovementEnabled(const FGameplayAbilityActorInfo* ActorInfo)
{
	const UCharacterMovementComponent* MovementComponent = ActorInfo ? Cast<UCharacterMovementComponent>(ActorInfo->MovementComponent.Get()) : nullptr;

	return MovementComponent && MovementComponent->IsActive() && MovementComponent->MovementMode != MOVE_None;
}
