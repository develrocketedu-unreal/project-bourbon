#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CombatConfigDataAsset.generated.h"

UCLASS(BlueprintType)
class BOURBON_API UCombatConfigDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	float GetMaxWalkSpeed() const { return MaxWalkSpeed; }
	float GetMaxAcceleration() const { return MaxAcceleration; }
	float GetBrakingDecelerationWalking() const { return BrakingDecelerationWalking; }
	float GetRotationRate() const { return RotationRate; }
	float GetMaxStepHeight() const { return MaxStepHeight; }

private:
	UPROPERTY(EditDefaultsOnly, Category = "Movement", meta = (ClampMin = "0.0", Units = "cm/s"))
	float MaxWalkSpeed = 420.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Movement", meta = (ClampMin = "0.0", Units = "cm/s^2"))
	float MaxAcceleration = 3200.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Movement", meta = (ClampMin = "0.0", Units = "cm/s^2"))
	float BrakingDecelerationWalking = 3200.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Movement", meta = (Units = "deg/s"))
	float RotationRate = 900.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Movement", meta = (ClampMin = "0.0", Units = "cm"))
	float MaxStepHeight = 15.0f;
};
