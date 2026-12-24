#include "UserInterface/Widgets/BaseWidget.h"

#include "UserInterface/GameWidgetSubsystem.h"
#include "UserInterface/ViewModels/Base/ViewModelBase.h"
#include "Utilities/GameInstanceUtility.h"
#include "View/MVVMView.h"
#include "View/MVVMViewClass.h"

bool UBaseWidget::TrySetViewModel(UViewModelBase* InViewModel)
{
	if (!IsValid(InViewModel))
	{
		return false;
	}

	if (UMVVMView* MVVMView = GetExtension<UMVVMView>())
	{
		MVVMView->SetViewModelByClass(InViewModel);
	}

	AssignedViewModel = InViewModel;

	return true;
}

void UBaseWidget::ClearViewModel()
{
	UViewModelBase* PreviousViewModel = AssignedViewModel.Get();

	AssignedViewModel = nullptr;

	UMVVMView* MVVMView = GetExtension<UMVVMView>();
	const UMVVMViewClass* ViewClass = MVVMView ? MVVMView->GetViewClass() : nullptr;

	if (!PreviousViewModel || !ViewClass)
	{
		return;
	}

	for (const FMVVMView_Source& Source : MVVMView->GetSources())
	{
		if (Source.Source == PreviousViewModel)
		{
			MVVMView->SetViewModel(ViewClass->GetSource(Source.ClassKey).GetName(), {});
		}
	}
}

void UBaseWidget::OnOpened()
{
	OpenedEvent.ExecuteIfBound();
}

void UBaseWidget::OnClosed()
{
	ClosedEvent.ExecuteIfBound();
}

void UBaseWidget::SetOpenedHandler(FSimpleDelegate Handler)
{
	OpenedEvent = MoveTemp(Handler);
}

void UBaseWidget::SetClosedHandler(FSimpleDelegate Handler)
{
	ClosedEvent = MoveTemp(Handler);
}

void UBaseWidget::SelfClose()
{
	UGameWidgetSubsystem* WidgetSubsystem = GameInstanceUtility::GetSubsystem<UGameWidgetSubsystem>(GetWorld());

	if (!WidgetSubsystem)
	{
		return;
	}

	WidgetSubsystem->Close(this);
}
