#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LevelProfileDataAsset.generated.h"

UCLASS(BlueprintType)
class BOURBON_API ULevelProfileDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	const TSoftObjectPtr<UWorld>& GetTargetLevel() const { return TargetLevel; }
	const TArray<TSoftObjectPtr<UObject>>& GetPreloadAssetArray() const { return PreloadAssetArray; }
	const TArray<TSoftClassPtr<UObject>>& GetPreloadClassArray() const { return PreloadClassArray; }

	TArray<FSoftObjectPath> GetPreloadPathArray() const;

	bool IsValidLevelPath() const
	{
		return TargetLevel.ToSoftObjectPath().IsValid();
	}

private:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Level", meta=(AllowPrivateAccess="true"))
	TSoftObjectPtr<UWorld> TargetLevel;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Level|Loading", meta=(AllowPrivateAccess="true"))
	TArray<TSoftObjectPtr<UObject>> PreloadAssetArray;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Level|Loading", meta=(AllowPrivateAccess="true"))
	TArray<TSoftClassPtr<UObject>> PreloadClassArray;
};
