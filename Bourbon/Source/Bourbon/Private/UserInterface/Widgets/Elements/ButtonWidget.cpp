#include "UserInterface/Widgets/Elements/ButtonWidget.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"

void UButtonWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (Button)
	{
		Button->OnClicked.AddUniqueDynamic(this, &ThisClass::HandleClicked);
	}
}

void UButtonWidget::SetLabel(const FText& InLabel)
{
	Label = InLabel;

	if (!InLabel.IsEmpty())
	{
		if (LabelText)
		{
			LabelText->SetText(InLabel);
		}
	}
}

void UButtonWidget::InitializeButton(const FText& InLabel, FSimpleDelegate OnClickedHandler)
{
	SetLabel(InLabel);

	ClickedEvent = MoveTemp(OnClickedHandler);
}

UWidget* UButtonWidget::GetFocusWidget() const
{
	return Button;
}

// ReSharper disable once CppMemberFunctionMayBeConst
void UButtonWidget::HandleClicked()
{
	ClickedEvent.ExecuteIfBound();
}
