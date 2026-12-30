#pragma once

#include "CoreMinimal.h"
#include "Data/DataAssets/Config/DropItemConfigDataAsset.h"
#include "Data/DataAssets/Config/GameConfigDataAsset.h"
#include "Data/DataAssets/Config/HeroConfigDataAsset.h"
#include "Engine/DataAsset.h"
#include "ConfigRegistryDataAsset.generated.h"

UCLASS(BlueprintType)
class BOURBON_API UConfigRegistryDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	const UGameConfigDataAsset* GetGameConfigDataAsset() const { return GameConfigDataAsset; }
	const UHeroConfigDataAsset* GetHeroConfigDataAsset() const { return HeroConfigDataAsset; }
	const UDropItemConfigDataAsset* GetDropItemConfigDataAsset() const { return DropItemConfigDataAsset; }

private:
	UPROPERTY(EditDefaultsOnly, Category = "Game")
	TObjectPtr<UGameConfigDataAsset> GameConfigDataAsset;

	UPROPERTY(EditDefaultsOnly, Category = "Hero")
	TObjectPtr<UHeroConfigDataAsset> HeroConfigDataAsset;

	UPROPERTY(EditDefaultsOnly, Category = "Drop Item")
	TObjectPtr<UDropItemConfigDataAsset> DropItemConfigDataAsset;
};
