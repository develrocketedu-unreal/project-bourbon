#pragma once

#include "Blueprint/UserWidget.h"
#include "GaugeWidget.generated.h"

class UImage;
class UProgressBar;

UCLASS(Abstract, Blueprintable)
class BOURBON_API UGaugeWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Gauge")
	void SetPercent(float Percent);

	UFUNCTION(BlueprintCallable, Category = "Gauge")
	void SetColor(FLinearColor Color);

	UFUNCTION(BlueprintCallable, Category = "Gauge")
	void PlayFlash(FLinearColor Color, float Duration);

	UFUNCTION(BlueprintCallable, Category = "Gauge")
	void PlayShake();

private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> GaugeBar;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> FlashBackground;

	UPROPERTY(Transient, meta = (BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> Flash;

	UPROPERTY(Transient, meta = (BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> Shake;
};
