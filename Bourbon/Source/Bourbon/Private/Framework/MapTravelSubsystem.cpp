#include "Framework/MapTravelSubsystem.h"

#include "CoreGlobals.h"
#include "Data/DataAssets/LevelProfileDataAsset.h"
#include "Engine/AssetManager.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AssertionMacros.h"
#include "Misc/MessageDialog.h"
#include "UserInterface/LoadingScreenSubsystem.h"
#include "UObject/UObjectGlobals.h"
#include "Utilities/KzLog.h"

void UMapTravelSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &ThisClass::HandlePostLoadMap);

	if (GEngine)
	{
		GEngine->OnTravelFailure().AddUObject(this, &ThisClass::HandleTravelFailure);
	}
}

void UMapTravelSubsystem::Deinitialize()
{
	FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);

	if (GEngine)
	{
		GEngine->OnTravelFailure().RemoveAll(this);
	}

	ClearRequest();

	ActiveLevelAssets.Reset();

	Super::Deinitialize();
}

bool UMapTravelSubsystem::TryOpenLevel(const TSoftObjectPtr<ULevelProfileDataAsset>& LevelProfile)
{
	if (bHasFatalError || !PendingDataAsset.IsNull() || IsEngineExitRequested())
	{
		return false;
	}

	UWorld* World = GetWorld();

	if (!World || !World->IsGameWorld())
	{
		FailRequest(TEXT("Cannot travel without a game world."));

		return false;
	}

	if (LevelProfile.IsNull())
	{
		FailRequest(TEXT("Cannot travel without a level profile."));

		return false;
	}

	SourceWorld = World;
	PendingDataAsset = LevelProfile;

	if (!TryShowLoading())
	{
		return false;
	}

	PendingLoad = UAssetManager::GetStreamableManager().RequestAsyncLoad(PendingDataAsset.ToSoftObjectPath(), FStreamableDelegate::CreateUObject(this, &ThisClass::HandleProfileLoaded));

	if (!PendingLoad)
	{
		FailRequest(FString::Printf(TEXT("Cannot start loading level profile: %s"), *PendingDataAsset.ToString()));

		return false;
	}

	return true;
}

void UMapTravelSubsystem::HandleProfileLoaded()
{
	if (!SourceWorld.IsValid() || SourceWorld.Get() != GetWorld())
	{
		FailRequest(FString::Printf(TEXT("Source world changed while loading level profile: %s"), *PendingDataAsset.ToString()));

		return;
	}

	const ULevelProfileDataAsset* Profile = PendingDataAsset.Get();

	if (!Profile)
	{
		FailRequest(FString::Printf(TEXT("Cannot load level profile: %s"), *PendingDataAsset.ToString()));

		return;
	}

	if (!Profile->IsValidLevelPath())
	{
		FailRequest(FString::Printf(TEXT("Invalid target level in profile: %s"), *PendingDataAsset.ToString()));

		return;
	}

	PendingLevel = Profile->GetTargetLevel();
	PendingAssetArray = Profile->GetPreloadPathArray();

	PendingLoad.Reset();

	if (PendingAssetArray.IsEmpty())
	{
		OpenPendingLevel();

		return;
	}

	PendingLoad = UAssetManager::GetStreamableManager().RequestAsyncLoad(PendingAssetArray, FStreamableDelegate::CreateUObject(this, &ThisClass::OpenPendingLevel));

	if (!PendingLoad)
	{
		FailRequest(FString::Printf(TEXT("Cannot start loading assets for level: %s"), *PendingLevel.ToString()));
	}
}

void UMapTravelSubsystem::OpenPendingLevel()
{
	if (!SourceWorld.IsValid() || SourceWorld.Get() != GetWorld())
	{
		FailRequest(FString::Printf(TEXT("Source world changed before opening level: %s"), *PendingLevel.ToString()));

		return;
	}

	for (const FSoftObjectPath& AssetPath : PendingAssetArray)
	{
		if (!AssetPath.ResolveObject())
		{
			FailRequest(FString::Printf(TEXT("Cannot preload asset %s for level %s."), *AssetPath.ToString(), *PendingLevel.ToString()));

			return;
		}
	}

	bOpeningLevel = true;

	UGameplayStatics::OpenLevelBySoftObjectPtr(this, PendingLevel);
}

bool UMapTravelSubsystem::TryBeginLevelFlow()
{
	if (bHasFatalError || IsEngineExitRequested())
	{
		return false;
	}

	// BeginPlay precedes PostLoadMap. Finish the incoming request before a flow can request its next level.
	LevelFlowWorld = GetWorld();

	if (!LevelFlowWorld.IsValid())
	{
		FailRequest(TEXT("Cannot start the level flow without a valid world."));

		return false;
	}

	return TryCompleteTravel(LevelFlowWorld.Get()) && TryShowLoading();
}

bool UMapTravelSubsystem::TryShowLoading()
{
	ULoadingScreenSubsystem* LoadingSubsystem = GetGameInstance()->GetSubsystem<ULoadingScreenSubsystem>();

	if (!LoadingSubsystem)
	{
		FailRequest(TEXT("The loading screen subsystem is unavailable."));

		return false;
	}

	if (!LoadingSubsystem->ShowLoading())
	{
		FailRequest(TEXT("Cannot display the required loading widget."));

		return false;
	}

	return true;
}

void UMapTravelSubsystem::FinishLoading() const
{
	if (!PendingDataAsset.IsNull())
	{
		return;
	}

	if (ULoadingScreenSubsystem* LoadingSubsystem = GetGameInstance()->GetSubsystem<ULoadingScreenSubsystem>())
	{
		LoadingSubsystem->HideLoading();
	}
}

// ReSharper disable once CppParameterMayBeConstPtrOrRef
void UMapTravelSubsystem::HandlePostLoadMap(UWorld* LoadedWorld)
{
	if (bHasFatalError || !LoadedWorld || LoadedWorld->GetGameInstance() != GetGameInstance() || LoadedWorld == SourceWorld.Get() || LoadedWorld == LevelFlowWorld.Get())
	{
		return;
	}

	if (TryCompleteTravel(LoadedWorld))
	{
		FinishLoading();
	}
}

bool UMapTravelSubsystem::TryCompleteTravel(const UWorld* LoadedWorld)
{
	if (bOpeningLevel && UWorld::RemovePIEPrefix(LoadedWorld->GetOutermost()->GetName()) == PendingLevel.ToSoftObjectPath().GetLongPackageName())
	{
		ActiveLevelAssets = MoveTemp(PendingLoad);
	}
	else
	{
		ActiveLevelAssets.Reset();

		if (bOpeningLevel)
		{
			FailRequest(FString::Printf(TEXT("Expected level %s but opened %s."), *PendingLevel.ToString(), *LoadedWorld->GetOutermost()->GetName()));

			return false;
		}
	}

	ClearRequest();

	return true;
}

// ReSharper disable once CppParameterMayBeConstPtrOrRef
// ReSharper disable once CppParameterMayBeConst
void UMapTravelSubsystem::HandleTravelFailure(UWorld* World, ETravelFailure::Type FailureType, const FString& Error)
{
	if (bOpeningLevel && World && World->GetGameInstance() == GetGameInstance())
	{
		FailRequest(FString::Printf(TEXT("Travel to %s failed (%s): %s"), *PendingLevel.ToString(), ETravelFailure::ToString(FailureType), *Error));
	}
}

void UMapTravelSubsystem::FailRequest(const FString& Reason)
{
	if (bHasFatalError)
	{
		return;
	}

	bHasFatalError = true;

	ClearRequest();
	FinishLoading();

	KzLog::LogError(Reason);

#if UE_BUILD_SHIPPING

	FMessageDialog::Open(EAppMsgCategory::Error, EAppMsgType::Ok, NSLOCTEXT("GrapeTravel", "LoadingFailed", "게임을 불러오는 중 오류가 발생했습니다. 게임을 종료합니다."));

	RequestEngineExit(Reason);

#else

	LowLevelFatalError(TEXT("%s"), *Reason);

#endif
}

void UMapTravelSubsystem::ClearRequest()
{
	if (PendingLoad)
	{
		PendingLoad->CancelHandle();
	}

	PendingLoad.Reset();
	PendingAssetArray.Reset();
	PendingDataAsset.Reset();
	PendingLevel.Reset();
	SourceWorld.Reset();

	bOpeningLevel = false;
}
