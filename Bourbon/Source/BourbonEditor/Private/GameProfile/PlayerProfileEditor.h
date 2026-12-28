#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SEditableTextBox;
class STextBlock;

class SPlayerProfileEditor : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPlayerProfileEditor) {}
	SLATE_END_ARGS()

	void Construct(const FArguments&);

private:
	void LoadProfile();
	FReply SaveProfile();

	TSharedPtr<SEditableTextBox> PlayerIdInput;
	TSharedPtr<STextBlock> StatusText;
	FGuid LoadedPlayerId;
	bool HasLoadedSave = false;
};
