#pragma once

#include "CoreMinimal.h"
#include "Data/DataAssets/Config/HeroConfigDataAsset.h"
#include "Engine/DataAsset.h"
#include "ConfigRegistryDataAsset.generated.h"

UCLASS(BlueprintType)
class BOURBON_API UConfigRegistryDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	const UHeroConfigDataAsset* GetHeroConfigDataAsset() const { return HeroConfigDataAsset; }

private:
	UPROPERTY(EditDefaultsOnly, Category = "Hero", meta = (Categories = "Hero"))
	TObjectPtr<UHeroConfigDataAsset> HeroConfigDataAsset;
};
