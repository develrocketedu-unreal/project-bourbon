#pragma once

#include "CoreMinimal.h"
#include "UserInterface/ViewModels/Base/ViewModelBase.h"
#include "BattleViewModel.generated.h"

class UAbilitySystemComponent;
class UGameplayAbility;
struct FGameplayTagContainer;
struct FOnAttributeChangeData;

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnInsufficientStamina, const FLinearColor&, float);

UCLASS()
class BOURBON_API UBattleViewModel : public UViewModelBase
{
	GENERATED_BODY()

public:
	bool TryInitialize(UAbilitySystemComponent& InAbilitySystemComponent);
	void Deinitialize(UAbilitySystemComponent& InAbilitySystemComponent) const;

	FOnInsufficientStamina OnInsufficientStamina;

private:
	void OnAbilityFailed(const UGameplayAbility* Ability, const FGameplayTagContainer& FailureTagContainer);
	void OnStaminaChanged(const FOnAttributeChangeData& ChangeData, float* Value);
	void OnUltimateChargeChanged(const FOnAttributeChangeData& ChangeData, float* Value);

	void RefreshStamina();
	void RefreshUltimateCharge();

	static FText FormatGauge(float Value, float Maximum);

	UPROPERTY(BlueprintReadOnly, FieldNotify, meta = (AllowPrivateAccess = "true"))
	float StaminaPercent = 0.0f;
	UPROPERTY(BlueprintReadOnly, FieldNotify, meta = (AllowPrivateAccess = "true"))
	float UltimatePercent = 0.0f;

	UPROPERTY(BlueprintReadOnly, FieldNotify, meta = (AllowPrivateAccess = "true"))
	FText StaminaText;
	UPROPERTY(BlueprintReadOnly, FieldNotify, meta = (AllowPrivateAccess = "true"))
	FText UltimateText;

	UPROPERTY(BlueprintReadOnly, FieldNotify, meta = (AllowPrivateAccess = "true"))
	FLinearColor StaminaColor;
	UPROPERTY(BlueprintReadOnly, FieldNotify, meta = (AllowPrivateAccess = "true"))
	FLinearColor UltimateColor;

	FLinearColor LowStaminaColor;
	float StaminaFlashDuration = 0.0f;
	FLinearColor DefaultUltimateColor;
	FLinearColor FullUltimateColor;

	float Stamina = 0.0f;
	float MaxStamina = 0.0f;

	float UltimateCharge = 0.0f;
	float MaxUltimateCharge = 0.0f;
};
