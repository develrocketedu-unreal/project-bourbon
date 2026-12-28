#include "Logic/Title/TitleLevelFlow.h"

#include "Data/GameProfile/GameProfileSubsystem.h"
#include "Utilities/GameInstanceUtility.h"

ATitleLevelFlow::ATitleLevelFlow()
{
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;
}

void ATitleLevelFlow::InitializeLevel(const FOnLevelInitialized OnCompleted)
{
	/*--임시 코드--*/
	const bool bSuccess = HandleMoveToNextLevel(true);
	/*----*/

	// UGameWidgetSubsystem* WidgetSubsystem = GameInstanceUtility::GetSubsystem<UGameWidgetSubsystem>(this);
	//
	// if (!WidgetSubsystem)
	// {
	// 	return;
	// }

	// UTitleViewModel* TitleViewModel = NewObject<UTitleViewModel>(this);

	// TitleViewModel->Initialize(HasProfile ,FOnCreateNewAccountRequested::FDelegate::CreateUObject(this, &ThisClass::HandleMoveToNextLevel));

	// TObjectPtr<UTitleWidget> OutWidget;
	// if (!WidgetSubsystem->TryRegisterAndOpen(TitleViewModel, OutWidget))
	// {
	// 	TitleViewModel->Deinitialize(this);
	// 	TitleViewModel = nullptr;
	//
	// 	return;
	// }

	OnCompleted.ExecuteIfBound(bSuccess);
}

// ReSharper disable once CppMemberFunctionMayBeConst
bool ATitleLevelFlow::HandleMoveToNextLevel(const bool NeedToNewAccount)
{
	UGameProfileSubsystem* ProfileSubsystem = GameInstanceUtility::GetSubsystem<UGameProfileSubsystem>(GetWorld());

	if (!ProfileSubsystem)
	{
		return false;
	}

	const bool bReady = NeedToNewAccount ? ProfileSubsystem->TryCreateGameProfile() : ProfileSubsystem->TryLoadGameProfile();

	return bReady && PlayNextLevel(NeedToNewAccount ? BattleLevelProfile : LobbyLevelProfile);
}
