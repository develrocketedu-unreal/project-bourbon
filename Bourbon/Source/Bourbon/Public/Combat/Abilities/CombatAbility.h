#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "CombatAbility.generated.h"

class UConfigRegistryDataAsset;

UCLASS(Abstract)
class BOURBON_API UCombatAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UCombatAbility();

protected:
	const UConfigRegistryDataAsset* GetConfigRegistryDataAsset() const;

	static bool IsMovementEnabled(const FGameplayAbilityActorInfo* ActorInfo);
};
