#pragma once

#include "CoreMinimal.h"
#include "Data/DataAssets/LevelProfileDataAsset.h"
#include "Logic/Common/LevelFlow.h"
#include "TitleLevelFlow.generated.h"

UCLASS()
class BOURBON_API ATitleLevelFlow : public ALevelFlow
{
	GENERATED_BODY()

public:
	ATitleLevelFlow();

protected:
	virtual void InitializeLevel(const FOnLevelInitialized OnCompleted) override;

private:
	bool HandleMoveToNextLevel(const bool NeedToNewAccount);

	UPROPERTY(EditInstanceOnly, Category="LevelProfile")
	TSoftObjectPtr<ULevelProfileDataAsset> BattleLevelProfile;
	UPROPERTY(EditInstanceOnly, Category="LevelProfile")
	TSoftObjectPtr<ULevelProfileDataAsset> LobbyLevelProfile;
};
