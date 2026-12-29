#pragma once

#include "CoreMinimal.h"
#include "Data/DataAssets/Config/CombatConfigDataAsset.h"
#include "HeroConfigDataAsset.generated.h"

UCLASS(BlueprintType)
class BOURBON_API UHeroConfigDataAsset : public UCombatConfigDataAsset
{
	GENERATED_BODY()

public:
	float GetDistance () const { return Distance; }
	float GetDuration () const { return Duration; }

private:
	UPROPERTY(EditDefaultsOnly, Category = "Dodge", meta = (ClampMin = "1.0", Units = "cm"))
	float Distance = 400.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Dodge", meta = (ClampMin = "0.01", Units = "s"))
	float Duration = 0.2f;
};
