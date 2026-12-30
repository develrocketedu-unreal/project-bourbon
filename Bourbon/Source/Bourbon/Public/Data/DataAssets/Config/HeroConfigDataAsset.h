#pragma once

#include "CoreMinimal.h"
#include "Data/DataAssets/Config/CombatConfigDataAsset.h"
#include "Enums/GameEnum.h"
#include "HeroConfigDataAsset.generated.h"

UCLASS(BlueprintType)
class BOURBON_API UHeroConfigDataAsset : public UCombatConfigDataAsset
{
	GENERATED_BODY()

public:
	const FCombatConfigInfo* GetConfigInfo(EHeroFormType FormType) const;

	float GetExperiencePickupRange() const { return ExperiencePickupRange; }

	float GetMaxStamina() const { return MaxStamina; }
	float GetStaminaRecoveryDelay() const { return StaminaRecoveryDelay; }
	float GetStaminaRecoveryInterval() const { return StaminaRecoveryInterval; }
	float GetStaminaRecoveryPerSecond() const { return StaminaRecoveryPerSecond; }

	float GetDodgeDistance() const { return DodgeDistance; }
	float GetDodgeDuration() const { return DodgeDuration; }
	float GetDodgeStaminaCost() const { return DodgeStaminaCost; }
	float GetPerfectDodgeWindow() const { return PerfectDodgeWindow; }
	float GetPerfectDodgeCharge() const { return PerfectDodgeCharge; }

	float GetParryWindow() const { return ParryWindow; }
	float GetParryAngle() const { return ParryAngle; }
	float GetParryKnockbackDistance() const { return ParryKnockbackDistance; }
	float GetParryStaminaCost() const { return ParryStaminaCost; }
	float GetParryCharge() const { return ParryCharge; }

	float GetMaxUltimateCharge() const { return MaxUltimateCharge; }

	const FLinearColor& GetStaminaColor() const { return StaminaColor; }
	const FLinearColor& GetLowStaminaColor() const { return LowStaminaColor; }
	float GetStaminaFlashDuration() const { return StaminaFlashDuration; }
	const FLinearColor& GetUltimateColor() const { return UltimateColor; }
	const FLinearColor& GetFullUltimateColor() const { return FullUltimateColor; }

private:
	UPROPERTY(EditDefaultsOnly, Category = "Forms")
	FCombatConfigInfo Chicken;
	UPROPERTY(EditDefaultsOnly, Category = "Forms")
	FCombatConfigInfo Tyranno;

	UPROPERTY(EditDefaultsOnly, Category = "Experience", meta = (ClampMin = "0.0", Units = "cm"))
	float ExperiencePickupRange = 200.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Stamina", meta = (ClampMin = "1.0"))
	float MaxStamina = 100.0f;
	UPROPERTY(EditDefaultsOnly, Category = "Stamina", meta = (ClampMin = "0.0", Units = "s"))
	float StaminaRecoveryDelay = 1.0f;
	UPROPERTY(EditDefaultsOnly, Category = "Stamina", meta = (ClampMin = "0.01", Units = "s"))
	float StaminaRecoveryInterval = 0.1f;
	UPROPERTY(EditDefaultsOnly, Category = "Stamina", meta = (ClampMin = "0.1"))
	float StaminaRecoveryPerSecond = 20.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Dodge", meta = (ClampMin = "1.0", Units = "cm"))
	float DodgeDistance = 400.0f;
	UPROPERTY(EditDefaultsOnly, Category = "Dodge", meta = (ClampMin = "0.01", Units = "s"))
	float DodgeDuration = 0.2f;
	UPROPERTY(EditDefaultsOnly, Category = "Dodge", meta = (ClampMin = "0.0"))
	float DodgeStaminaCost = 40.0f;
	UPROPERTY(EditDefaultsOnly, Category = "Dodge", meta = (ClampMin = "0.0", Units = "s"))
	float PerfectDodgeWindow = 0.15f;
	UPROPERTY(EditDefaultsOnly, Category = "Dodge", meta = (ClampMin = "0.0"))
	float PerfectDodgeCharge = 10.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Parry", meta = (ClampMin = "0.001", Units = "s"))
	float ParryWindow = 0.12f;
	/** Full horizontal angle centered on the hero's facing direction. */
	UPROPERTY(EditDefaultsOnly, Category = "Parry", meta = (ClampMin = "0.0", ClampMax = "360.0", Units = "deg"))
	float ParryAngle = 90.0f;
	UPROPERTY(EditDefaultsOnly, Category = "Parry", meta = (ClampMin = "0.0", Units = "cm"))
	float ParryKnockbackDistance = 300.0f;
	UPROPERTY(EditDefaultsOnly, Category = "Parry", meta = (ClampMin = "0.0"))
	float ParryStaminaCost = 20.0f;
	UPROPERTY(EditDefaultsOnly, Category = "Parry", meta = (ClampMin = "0.0"))
	float ParryCharge = 10.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Ultimate", meta = (ClampMin = "1.0"))
	float MaxUltimateCharge = 100.0f;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	FLinearColor StaminaColor = FLinearColor(0.11f, 0.86f, 0.43f);
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	FLinearColor LowStaminaColor = FLinearColor(1.0f, 0.19f, 0.08f);
	UPROPERTY(EditDefaultsOnly, Category = "UI", meta = (ClampMin = "0.01", Units = "s"))
	float StaminaFlashDuration = 0.2f;
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	FLinearColor UltimateColor = FLinearColor(1.0f, 0.57f, 0.06f);
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	FLinearColor FullUltimateColor = FLinearColor(1.0f, 0.91f, 0.38f);
};
