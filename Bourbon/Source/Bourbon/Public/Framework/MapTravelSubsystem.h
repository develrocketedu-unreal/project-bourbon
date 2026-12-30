#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineBaseTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Utilities/SubsystemGetter.h"
#include "MapTravelSubsystem.generated.h"

class ULevelProfileDataAsset;
struct FStreamableHandle;

UCLASS()
class BOURBON_API UMapTravelSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	SUBSYSTEM_GETTER()

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	bool TryOpenLevel(const TSoftObjectPtr<ULevelProfileDataAsset>& LevelProfile);
	bool TryBeginLevelFlow();
	void FinishLoading() const;

private:
	void HandleProfileLoaded();
	bool TryShowLoading();
	void OpenPendingLevel();
	void HandlePostLoadMap(UWorld* LoadedWorld);
	bool TryCompleteTravel(const UWorld* LoadedWorld);
	void HandleTravelFailure(UWorld* World, ETravelFailure::Type FailureType, const FString& Error);
	void FailRequest(const FString& Reason);
	void ClearRequest();

	TWeakObjectPtr<UWorld> SourceWorld;
	TWeakObjectPtr<UWorld> LevelFlowWorld;
	TSoftObjectPtr<ULevelProfileDataAsset> PendingDataAsset;
	TSoftObjectPtr<UWorld> PendingLevel;
	TArray<FSoftObjectPath> PendingAssetArray;
	TSharedPtr<FStreamableHandle> PendingLoad;
	TSharedPtr<FStreamableHandle> ActiveLevelAssets;

	bool bOpeningLevel = false;
	bool bHasFatalError = false;
};
