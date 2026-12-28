#include "BBProtoPanel.h"
#include "DesktopPlatformModule.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Widgets/Input/SComboButton.h"
#include "Misc/Paths.h"
#include "Styling/AppStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/STextBlock.h"

void SBBProtoPanel::Construct(const FArguments&)
{
	Draft = BB::FSettings::Load();

	ChildSlot
	[
		SNew(SBorder).Padding(16)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)
			[
				SNew(STextBlock).Text(FText::FromString(TEXT("Select Excel Workbooks to Import"))).Font(FAppStyle::GetFontStyle("HeadingExtraSmall"))
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1)
				[
					SAssignNew(Folder, SEditableTextBox).Text(FText::FromString(Draft.Folder)).OnTextCommitted_Lambda([this](const FText&, ETextCommit::Type) { Preview(); })
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(6, 0)
				[
					SNew(SButton).Text(FText::FromString(TEXT("Browse..."))).OnClicked(this, &SBBProtoPanel::Browse)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6, 0)
				[
					SNew(STextBlock).Text(FText::FromString(TEXT("Branch")))
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SAssignNew(Branch, SComboButton).OnGetMenuContent(this, &SBBProtoPanel::BranchMenu)
					.ButtonContent()[SNew(STextBlock).Text_Lambda([this]() { return FText::FromString(Draft.Branch); })]
				]
			]
			+ SVerticalBox::Slot().FillHeight(1).Padding(0, 12)
			[
				SAssignNew(Files, SScrollBox)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)
			[
				SAssignNew(Status, STextBlock).AutoWrapText(true)
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
			[
				SNew(SButton).ButtonStyle(FAppStyle::Get(), "PrimaryButton").Text(FText::FromString(TEXT("Save Settings"))).OnClicked(this, &SBBProtoPanel::Save)
			]
		]
	];

	Preview();
}

void SBBProtoPanel::Preview()
{
	FString Path = Folder->GetText().ToString().TrimStartAndEnd();
	FPaths::NormalizeDirectoryName(Path);

	const bool bChanged = Draft.Folder != Path;

	Draft.Folder = Path;

	const TArray<FString> PathArray = Draft.Discover();

	if (bChanged)
	{
		Draft.FileArray = PathArray;
	}

	Draft.FileArray.RemoveAll([&PathArray](const FString& File) { return !PathArray.Contains(File); });
	Files->ClearChildren();
	Status->SetText(FText::FromString(TEXT("Validation and import use your saved settings.")));

	for (const FString& File : PathArray)
	{
		FString Label = File;
		FPaths::MakePathRelativeTo(Label, *(Path / TEXT("")));
		const bool bShared = BB::FSettings::IsShared(File);

		if (bShared)
		{
			Draft.FileArray.AddUnique(File);
		}

		Files->AddSlot().Padding(2, 4)
		[
			SNew(SCheckBox).IsEnabled(!bShared).IsChecked(Draft.FileArray.Contains(File) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked).OnCheckStateChanged_Lambda([this, File](const ECheckBoxState State)
			{
				if (State == ECheckBoxState::Checked)
				{
					Draft.FileArray.AddUnique(File);
				}
				else
				{
					Draft.FileArray.Remove(File);
				}

				Status->SetText(FText::FromString(TEXT("Save your changes to apply them.")));
			})
			[
				SNew(STextBlock).Text(FText::FromString(Label))
			]
		];
	}

	if (PathArray.IsEmpty())
	{
		Files->AddSlot()[SNew(STextBlock).Text(FText::FromString(TEXT("No .xlsx or .xlsm files found in the selected folder.")))];
	}
}

TSharedRef<SWidget> SBBProtoPanel::BranchMenu()
{
	FMenuBuilder Menu(true, nullptr);
	TArray<FString> ChoiceArray;

	for (const FString& File : Draft.FileArray)
	{
		if (!FPaths::GetBaseFilename(File).Equals(TEXT("Branch"), ESearchCase::IgnoreCase))
		{
			continue;
		}

		TArray<BB::FSheet> SheetArray;
		FString Error;

		if (!BB::ReadWorkbook(File, SheetArray, Error))
		{
			Status->SetText(FText::FromString(Error));

			break;
		}

		for (const auto& [Name, RowMap] : SheetArray)
		{
			if (Name == TEXT("Branch") && RowMap.Contains(1))
			{
				for (const auto& Pair : RowMap.FindChecked(1))
				{
					if (Pair.Key > 0 && !Pair.Value.TrimStartAndEnd().IsEmpty())
					{
						ChoiceArray.AddUnique(Pair.Value.TrimStartAndEnd());
					}
				}
			}
		}

		break;
	}

	if (ChoiceArray.IsEmpty())
	{
		ChoiceArray.Add(TEXT("DEV"));
	}

	for (const FString& Choice : ChoiceArray)
	{
		Menu.AddMenuEntry(FText::FromString(Choice), FText::GetEmpty(), FSlateIcon(), FUIAction(FExecuteAction::CreateLambda([this, Choice]()
		{
			Draft.Branch = Choice;
			Status->SetText(FText::FromString(TEXT("Save your changes to apply them.")));
		})));
	}

	return Menu.MakeWidget();
}

FReply SBBProtoPanel::Browse()
{
	FString Path;
	IDesktopPlatform* Platform = FDesktopPlatformModule::Get();

	if (Platform && Platform->OpenDirectoryDialog(FSlateApplication::Get().FindBestParentWindowHandleForDialogs(AsShared()), TEXT("Select Excel Folder"), Folder->GetText().ToString(), Path))
	{
		Folder->SetText(FText::FromString(Path));

		Preview();
	}

	return FReply::Handled();
}

FReply SBBProtoPanel::Save()
{
	Preview();

	if (!Draft.FileArray.ContainsByPredicate([](const FString& File) { return !BB::FSettings::IsShared(File); }))
	{
		Status->SetText(FText::FromString(TEXT("Select at least one table to import.")));

		return FReply::Handled();
	}

	Draft.FileArray.Sort();
	Draft.Save();
	Status->SetText(FText::FromString(TEXT("Settings saved.")));

	return FReply::Handled();
}
