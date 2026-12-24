#pragma once

#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "Logic/Common/LevelFlow.h"
#include "GameWorldSettings.generated.h"

UCLASS()
class BOURBON_API AGameWorldSettings : public AWorldSettings
{
	GENERATED_BODY()

public:
	template <typename TLevelFlow>
	static TLevelFlow* GetLevelFlow(const UWorld* World)
	{
		const AGameWorldSettings* WorldSettings = World ? Cast<AGameWorldSettings>(World->GetWorldSettings()) : nullptr;
	
		return WorldSettings && IsValid(WorldSettings->LevelFlow) ? Cast<TLevelFlow>(WorldSettings->LevelFlow.Get()) : nullptr;
	}

private:
	UPROPERTY(EditInstanceOnly, Category = "Level Flow")
	TObjectPtr<ALevelFlow> LevelFlow;
};
