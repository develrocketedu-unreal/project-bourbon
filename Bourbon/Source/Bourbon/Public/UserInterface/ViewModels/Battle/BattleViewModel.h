#pragma once

#include "CoreMinimal.h"
#include "UserInterface/ViewModels/Base/ViewModelBase.h"
#include "BattleViewModel.generated.h"

class AHeroCharacter;
struct FOnAttributeChangeData;

UCLASS()
class BOURBON_API UBattleViewModel : public UViewModelBase
{
	GENERATED_BODY()

public:
	void Initialize(AHeroCharacter& Hero);
	void Deinitialize();

private:
	void OnAttributeChanged(const FOnAttributeChangeData& Change);
	void Refresh();

	TWeakObjectPtr<AHeroCharacter> HeroCharacter;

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
};
