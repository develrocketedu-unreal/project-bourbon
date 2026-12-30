#pragma once

#include "GameFramework/WorldSettings.h"
#include "Logic/Common/LevelFlow.h"
#include "GameWorldSettings.generated.h"

UCLASS()
class BOURBON_API AGameWorldSettings : public AWorldSettings
{
	GENERATED_BODY()

public:
	ALevelFlow* GetLevelFlow() const { return LevelFlow; }

private:
	UPROPERTY(EditInstanceOnly, Category = "Level Flow")
	TObjectPtr<ALevelFlow> LevelFlow;
};
