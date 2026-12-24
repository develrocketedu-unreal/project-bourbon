#pragma once

#include "Blueprint/UserWidget.h"
#include "ButtonWidget.generated.h"

class UButton;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FButtonWidgetClicked);

UCLASS(Abstract, Blueprintable)
class BOURBON_API UButtonWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void InitializeButton(const FText& InLabel, FSimpleDelegate OnClickedHandler);
	UFUNCTION(BlueprintSetter, Category="Button")
	void SetLabel(const FText& InLabel);

	UWidget* GetFocusWidget() const;

protected:
	virtual void NativeOnInitialized() override;

private:
	UFUNCTION()
	void HandleClicked();

	UPROPERTY(BlueprintReadWrite, BlueprintSetter=SetLabel, Category="Button", meta=(AllowPrivateAccess="true"))
	FText Label;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UButton> Button;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> LabelText;

	FSimpleDelegate ClickedEvent;
};
