#include "Logic/Common/LevelFlow.h"

#include "Framework/MapTravelSubsystem.h"
#include "Utilities/GameInstanceUtility.h"
#include "Utilities/KzLog.h"

void ALevelFlow::BeginPlay()
{
	Super::BeginPlay();

	TravelSubsystem = GameInstanceUtility::GetSubsystem<UMapTravelSubsystem>(GetWorld());

	if (!TravelSubsystem || !TravelSubsystem->TryBeginLevelFlow())
	{
		return;
	}

	bInitializingLevel = true;

	InitializeLevel(FOnLevelInitialized::CreateUObject(this, &ThisClass::HandleLevelInitialized));
}

void ALevelFlow::HandleLevelInitialized(const bool bSuccess)
{
	if (!bInitializingLevel)
	{
		return;
	}

	bInitializingLevel = false;

	if (!bSuccess)
	{
		KzLog::ScreenLogError(TEXT("Level initialization failed."));
	}

	if (TravelSubsystem)
	{
		TravelSubsystem->FinishLoading();
	}
}

void ALevelFlow::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	bInitializingLevel = false;

	ReleaseLevel();

	Super::EndPlay(EndPlayReason);
}

bool ALevelFlow::PlayNextLevel(const TSoftObjectPtr<ULevelProfileDataAsset>& LevelProfile) const
{
	if (!TravelSubsystem)
	{
		return false;
	}

	if (!TravelSubsystem->TryOpenLevel(LevelProfile))
	{
		KzLog::ScreenLogError(TEXT("TryOpenLevel failed."));

		return false;
	}

	return true;
}
