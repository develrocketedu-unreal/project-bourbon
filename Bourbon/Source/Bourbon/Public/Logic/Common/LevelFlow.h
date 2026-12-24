#pragma once

#include "Data/DataAssets/LevelProfileDataAsset.h"
#include "Framework/MapTravelSubsystem.h"
#include "GameFramework/Actor.h"
#include "LevelFlow.generated.h"

DECLARE_DELEGATE_OneParam(FOnLevelInitialized, bool);

UCLASS(Abstract, Blueprintable)
class BOURBON_API ALevelFlow : public AActor
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// Report success or failure on the game thread after initialization finishes.
	virtual void InitializeLevel(const FOnLevelInitialized OnCompleted) { OnCompleted.ExecuteIfBound(true); }
	virtual void ReleaseLevel() {}

	bool PlayNextLevel(const TSoftObjectPtr<ULevelProfileDataAsset>& LevelProfile) const;

private:
	void HandleLevelInitialized(bool bSuccess);
	
	UPROPERTY(Transient)
	TObjectPtr<UMapTravelSubsystem> TravelSubsystem;

	bool bInitializingLevel = false;
};
