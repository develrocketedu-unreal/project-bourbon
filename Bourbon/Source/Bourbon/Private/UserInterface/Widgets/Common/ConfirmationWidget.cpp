#include "UserInterface/Widgets/Common/ConfirmationWidget.h"

#include "Components/TextBlock.h"
#include "UserInterface/ViewModels/Common/ConfirmationViewModel.h"
#include "UserInterface/Widgets/Elements/ButtonWidget.h"
#include "Utilities/KzLog.h"

bool UConfirmationWidget::TrySetViewModel(UViewModelBase* InViewModel)
{
	const UConfirmationViewModel* ViewModel = Cast<UConfirmationViewModel>(InViewModel);

	if (!ViewModel || !ConfirmButton || !CancelButton || !MessageText || !Super::TrySetViewModel(InViewModel))
	{
		return false;
	}

	return true;
}

void UConfirmationWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!ConfirmButton || !CancelButton)
	{
		KzLog::LogError(TEXT("Confirmation widget requires ConfirmButton and CancelButton."));

		return;
	}

	ConfirmButton->InitializeButton(FText::GetEmpty(),FSimpleDelegate::CreateUObject(this, &ThisClass::HandleConfirmClicked));
	CancelButton->InitializeButton(FText::GetEmpty(),FSimpleDelegate::CreateUObject(this, &ThisClass::HandleCancelClicked));
}

UWidget* UConfirmationWidget::GetInitialFocusWidget() const
{
	return ConfirmButton ? ConfirmButton->GetFocusWidget() : nullptr;
}

void UConfirmationWidget::HandleConfirmClicked()
{
	if (const UConfirmationViewModel* ViewModel = GetViewModel<UConfirmationViewModel>())
	{
		SelfClose();

		ViewModel->SetResult(true);
	}
}

void UConfirmationWidget::HandleCancelClicked()
{
	if (const UConfirmationViewModel* ViewModel = GetViewModel<UConfirmationViewModel>())
	{
		SelfClose();

		ViewModel->SetResult(false);
	}
}
