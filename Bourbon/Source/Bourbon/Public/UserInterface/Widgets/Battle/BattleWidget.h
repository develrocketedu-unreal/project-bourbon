#pragma once

#include "CoreMinimal.h"
#include "UserInterface/Widgets/BaseWidget.h"
#include "BattleWidget.generated.h"

class UGaugeWidget;

UCLASS()
class BOURBON_API UBattleWidget : public UBaseWidget
{
	GENERATED_BODY()

public:
	virtual bool TrySetViewModel(UViewModelBase* InViewModel) override;
	virtual void ClearViewModel() override;

private:
	void OnInsufficientStamina(const FLinearColor& Color, float Duration);

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget, AllowPrivateAccess = "true"))
	TObjectPtr<UGaugeWidget> StaminaBar;
};
