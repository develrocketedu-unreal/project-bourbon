#include "UserInterface/Widgets/DialogWidget.h"

#include "Components/Widget.h"

void UDialogWidget::FocusInitialWidget() const
{
	if (UWidget* FocusWidget = GetInitialFocusWidget())
	{
		FocusWidget->SetUserFocus(GetOwningPlayer());
	}
}
