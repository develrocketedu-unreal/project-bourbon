#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Mass/EntityHandle.h"
#include "CombatUnit.generated.h"

// References an actor or a Mass entity in the current world.
USTRUCT()
struct BOURBON_API FCombatUnit
{
	GENERATED_BODY()

	FCombatUnit() = default;
	explicit FCombatUnit(AActor* InActor) : Actor(InActor) {}
	explicit FCombatUnit(const FMassEntityHandle InEntityHandle) : EntityHandle(InEntityHandle) {}

	AActor* GetActor() const { return Actor.Get(); }
	FMassEntityHandle GetEntityHandle() const { return EntityHandle; }

private:
	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> Actor;

	UPROPERTY(Transient)
	FMassEntityHandle EntityHandle;
};
