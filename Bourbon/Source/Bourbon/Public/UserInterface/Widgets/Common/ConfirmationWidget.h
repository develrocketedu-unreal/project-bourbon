#pragma once

#include "CoreMinimal.h"
#include "UserInterface/Widgets/DialogWidget.h"
#include "ConfirmationWidget.generated.h"

class UButtonWidget;
class USizeBox;
class UTextBlock;

UCLASS()
class BOURBON_API UConfirmationWidget : public UDialogWidget
{
	GENERATED_BODY()

public:
	virtual bool TrySetViewModel(UViewModelBase* InViewModel) override;

protected:
	virtual void NativeOnInitialized() override;

	virtual UWidget* GetInitialFocusWidget() const override;

private:
	UFUNCTION()
	void HandleConfirmClicked();

	UFUNCTION()
	void HandleCancelClicked();

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget, AllowPrivateAccess="true"))
	TObjectPtr<UButtonWidget> ConfirmButton;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget, AllowPrivateAccess="true"))
	TObjectPtr<UButtonWidget> CancelButton;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget, AllowPrivateAccess="true"))
	TObjectPtr<UTextBlock> MessageText;
};
