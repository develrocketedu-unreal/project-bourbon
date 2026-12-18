#pragma once

#include "KZPipeline.h"
#include "Widgets/SCompoundWidget.h"

class SEditableTextBox;
class SComboButton;
class STextBlock;
class SScrollBox;

class SKZProtoPanel final : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SKZProtoPanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);

private:
	FReply Browse();
	FReply Save();
	TSharedRef<SWidget> BranchMenu();
	void Preview();

	TSharedPtr<SEditableTextBox> Folder;
	TSharedPtr<SComboButton> Branch;
	TSharedPtr<STextBlock> Status;
	TSharedPtr<SScrollBox> Files;
	KZ::FSettings Draft;
};
