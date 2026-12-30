#include "Utilities/CommonUtility.h"

#include "UserInterface/GameWidgetSubsystem.h"
#include "UserInterface/Widgets/Common/ConfirmationWidget.h"

bool FCommonUtility::TryOpenConfirmation(UWorld* World, const EConfirmationType ConfirmationType, FConfirmationResult::FDelegate ResultHandler)
{
	UGameWidgetSubsystem* WidgetSubsystem = UGameWidgetSubsystem::Get(World);

	if (!WidgetSubsystem)
	{
		return false;
	}

	UConfirmationViewModel* ViewModel = NewObject<UConfirmationViewModel>(World);

	if (!ViewModel->TryInitialize(MoveTemp(ResultHandler), ConfirmationType))
	{
		return false;
	}

	if (UGameWidgetSubsystem::IsOpened(WidgetSubsystem->Get<UConfirmationWidget>()))
	{
		return WidgetSubsystem->OpenNew<UConfirmationWidget>(ViewModel) != nullptr;
	}

	TObjectPtr<UConfirmationWidget> ConfirmationWidget;

	return WidgetSubsystem->TryRegisterAndOpen(ViewModel, ConfirmationWidget);
}
