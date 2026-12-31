#pragma once

#include "CoreMinimal.h"
#include "Combat/CombatHitContext.h"
#include "Combat/CombatHitResult.h"

class UWorld;

namespace CombatUtility
{
	BOURBON_API FCombatHitResult ResolveHit(const UWorld* World, const FCombatHitContext& HitContext);
	BOURBON_API void ResolveKnockbackCollision(const FCombatUnit& KnockedBackUnit, const FCombatUnit& OtherUnit, float Speed);
	BOURBON_API bool IsValidTarget(const UWorld* World, const FCombatUnit& Target);
}
