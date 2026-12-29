#pragma once

#include "CoreMinimal.h"
#include "Combat/CombatUnit.h"
#include "CombatHitContext.generated.h"

USTRUCT()
struct BOURBON_API FCombatHitContext
{
	GENERATED_BODY()

public:
	FCombatHitContext() = default;
	FCombatHitContext(const FCombatUnit& InAttacker, const FCombatUnit& InTarget, const float InAttackPower, const FVector& InAttackDirection, const bool bInCanParry) : Attacker(InAttacker), Target(InTarget), AttackPower(InAttackPower), AttackDirection(InAttackDirection), bCanParry(bInCanParry) {}

	const FCombatUnit& GetAttacker() const { return Attacker; }
	AActor* GetAttackerActor() const { return Attacker.GetActor(); }

	const FCombatUnit& GetTarget() const { return Target; }
	AActor* GetTargetActor() const { return Target.GetActor(); }

	float GetAttackPower() const { return AttackPower; }
	const FVector& GetAttackDirection() const { return AttackDirection; }
	bool CanParry() const { return bCanParry; }

private:
	UPROPERTY()
	FCombatUnit Attacker;

	UPROPERTY()
	FCombatUnit Target;

	UPROPERTY()
	float AttackPower = 0.0f;

	// World-space attack direction at impact. For projectiles, use the projectile's direction of travel.
	UPROPERTY()
	FVector AttackDirection = FVector::ZeroVector;

	UPROPERTY()
	bool bCanParry = false;
};
