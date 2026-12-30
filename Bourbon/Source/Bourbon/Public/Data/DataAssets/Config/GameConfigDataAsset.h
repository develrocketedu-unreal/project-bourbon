#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameConfigDataAsset.generated.h"

UCLASS(BlueprintType)
class BOURBON_API UGameConfigDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	float GetBaseKnockbackSpeed() const { return BaseKnockbackSpeed; }
	float GetKnockbackDamagePerMeterPerSecond() const { return KnockbackDamagePerMeterPerSecond; }

private:
	/** Speed at the hero's unmodified knockback distance. */
	UPROPERTY(EditDefaultsOnly, Category = "Knockback", meta = (ClampMin = "1.0", Units = "cm/s"))
	float BaseKnockbackSpeed = 1000.0f;

	/** Damage dealt to each enemy for every meter per second of knockback speed. */
	UPROPERTY(EditDefaultsOnly, Category = "Knockback", meta = (ClampMin = "0.0"))
	float KnockbackDamagePerMeterPerSecond = 5.0f;
};
