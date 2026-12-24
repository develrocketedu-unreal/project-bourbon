#pragma once

#include "UserInterface/Widgets/BaseWidget.h"
#include "DialogWidget.generated.h"

class UWidget;

UCLASS(Abstract)
class BOURBON_API UDialogWidget : public UBaseWidget
{
	GENERATED_BODY()

public:
	void FocusInitialWidget() const;

protected:
	virtual UWidget* GetInitialFocusWidget() const { return nullptr; }
};
