#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CombatConfigDataAsset.generated.h"

class UAnimInstance;
class UGameplayAbility;
class USkeletalMesh;

UCLASS(BlueprintType)
class BOURBON_API UCombatConfigDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	USkeletalMesh* GetSkeletalMesh() const { return SkeletalMesh; }
	TSubclassOf<UAnimInstance> GetAnimInstanceClass() const { return AnimInstanceClass; }

	float GetCapsuleRadius() const { return CapsuleRadius; }
	float GetCapsuleHalfHeight() const { return CapsuleHalfHeight; }

	const TArray<TSubclassOf<UGameplayAbility>>& GetCombatAbilityArray() const { return CombatAbilityArray; }

	float GetMaxWalkSpeed() const { return MaxWalkSpeed; }
	float GetMaxAcceleration() const { return MaxAcceleration; }
	float GetBrakingDecelerationWalking() const { return BrakingDecelerationWalking; }
	float GetRotationRate() const { return RotationRate; }
	float GetMaxStepHeight() const { return MaxStepHeight; }

private:
	UPROPERTY(EditDefaultsOnly, Category = "Appearance")
	TObjectPtr<USkeletalMesh> SkeletalMesh;
	UPROPERTY(EditDefaultsOnly, Category = "Appearance")
	TSubclassOf<UAnimInstance> AnimInstanceClass;

	UPROPERTY(EditDefaultsOnly, Category = "Collision", meta = (ClampMin = "1.0", Units = "cm"))
	float CapsuleRadius = 24.0f;
	UPROPERTY(EditDefaultsOnly, Category = "Collision", meta = (ClampMin = "1.0", Units = "cm"))
	float CapsuleHalfHeight = 36.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Abilities")
	TArray<TSubclassOf<UGameplayAbility>> CombatAbilityArray;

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
