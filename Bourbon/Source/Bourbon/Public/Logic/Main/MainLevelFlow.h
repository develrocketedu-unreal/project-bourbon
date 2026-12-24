#pragma once

#include "CoreMinimal.h"
#include "Data/DataAssets/LevelProfileDataAsset.h"
#include "Logic/Common/LevelFlow.h"
#include "MainLevelFlow.generated.h"

UCLASS()
class BOURBON_API AMainLevelFlow : public ALevelFlow
{
	GENERATED_BODY()

public:
	AMainLevelFlow();

protected:
	virtual void InitializeLevel(const FOnLevelInitialized OnCompleted) override;

private:
	UPROPERTY(EditAnywhere, Category = "Startup")
	bool UseTestPlay;

	UPROPERTY(EditAnywhere, Category = "Startup")
	TSoftObjectPtr<ULevelProfileDataAsset> TestLevelProfile;
	UPROPERTY(EditAnywhere, Category = "Startup")
	TSoftObjectPtr<ULevelProfileDataAsset> NormalLevelProfile;
};
