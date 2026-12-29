#pragma once

#include "CoreMinimal.h"
#include "Enums/GameEnum.h"
#include "CombatHitResult.generated.h"

USTRUCT()
struct BOURBON_API FCombatHitResult
{
	GENERATED_BODY()

public:
	FCombatHitResult() = default;
	FCombatHitResult(const ECombatHitType InHitType, const float InFinalDamage) : HitType(InHitType), FinalDamage(InFinalDamage) {}

	ECombatHitType GetHitType() const { return HitType; }
	float GetFinalDamage() const { return FinalDamage; }

private:
	UPROPERTY()
	ECombatHitType HitType = ECombatHitType::None;

	UPROPERTY()
	float FinalDamage = 0.0f;
};
