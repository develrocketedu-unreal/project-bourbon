#include "GameProfile/PlayerProfileEditor.h"

#include "Data/GameProfile/GameProfile.h"
#include "Editor.h"
#include "Kismet/GameplayStatics.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "BourbonPlayerProfileEditor"

namespace
{
	const FString LocalSlotName = TEXT("GameProfile");
	constexpr int32 LocalUserIndex = 0;
}

void SPlayerProfileEditor::Construct(const FArguments&)
{
	ChildSlot
	[
		SNew(SBorder).Padding(12)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
			[
				SNew(STextBlock).Text(LOCTEXT("PlayerIdLabel", "Player ID"))
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
			[
				SAssignNew(PlayerIdInput, SEditableTextBox).HintText(LOCTEXT("PlayerIdHint", "Enter a GUID"))
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0, 0, 0, 8)
			[
				SNew(SButton).Text(LOCTEXT("Save", "Save")).OnClicked(this, &SPlayerProfileEditor::SaveProfile)
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SAssignNew(StatusText, STextBlock)
			]
		]
	];

	LoadProfile();
}

void SPlayerProfileEditor::LoadProfile()
{
	if (!UGameplayStatics::DoesSaveGameExist(LocalSlotName, LocalUserIndex))
	{
		StatusText->SetText(LOCTEXT("NoProfile", "No local player profile found. Enter a Player ID to create one."));

		return;
	}

	const UGameProfile* SaveGame = Cast<UGameProfile>(UGameplayStatics::LoadGameFromSlot(LocalSlotName, LocalUserIndex));

	if (!SaveGame)
	{
		StatusText->SetText(LOCTEXT("LoadFailed", "Could not load the local player profile."));

		return;
	}

	HasLoadedSave = true;
	LoadedPlayerId = SaveGame->GetPlayerId();

	if (LoadedPlayerId.IsValid())
	{
		PlayerIdInput->SetText(FText::FromString(LoadedPlayerId.ToString(EGuidFormats::DigitsWithHyphens)));
	}
}

FReply SPlayerProfileEditor::SaveProfile()
{
	if (GEditor && GEditor->PlayWorld)
	{
		StatusText->SetText(LOCTEXT("PlaySessionActive", "Stop the play session before editing the local player profile."));
		return FReply::Handled();
	}

	FGuid PlayerId;
	if (!FGuid::Parse(PlayerIdInput->GetText().ToString().TrimStartAndEnd(), PlayerId) || !PlayerId.IsValid())
	{
		StatusText->SetText(LOCTEXT("InvalidPlayerId", "Enter a valid, non-zero GUID."));

		return FReply::Handled();
	}

	const bool HasSavedProfile = UGameplayStatics::DoesSaveGameExist(LocalSlotName, LocalUserIndex);
	UGameProfile* SaveGame = HasSavedProfile ? Cast<UGameProfile>(UGameplayStatics::LoadGameFromSlot(LocalSlotName, LocalUserIndex)) : NewObject<UGameProfile>();

	if (HasSavedProfile != HasLoadedSave || !SaveGame || (HasLoadedSave && SaveGame->GetPlayerId() != LoadedPlayerId))
	{
		StatusText->SetText(LOCTEXT("SaveChanged", "Could not verify the saved profile. Reopen this tab before saving."));

		return FReply::Handled();
	}

	SaveGame->SetPlayerId(PlayerId);

	if (!UGameplayStatics::SaveGameToSlot(SaveGame, LocalSlotName, LocalUserIndex))
	{
		StatusText->SetText(LOCTEXT("SaveFailed", "Could not save the player profile."));

		return FReply::Handled();
	}

	HasLoadedSave = true;
	LoadedPlayerId = PlayerId;
	PlayerIdInput->SetText(FText::FromString(PlayerId.ToString(EGuidFormats::DigitsWithHyphens)));
	StatusText->SetText(LOCTEXT("Saved", "Player profile saved."));

	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
