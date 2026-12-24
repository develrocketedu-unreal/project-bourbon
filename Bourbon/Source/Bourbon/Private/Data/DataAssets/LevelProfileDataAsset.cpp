#include "Data/DataAssets/LevelProfileDataAsset.h"

TArray<FSoftObjectPath> ULevelProfileDataAsset::GetPreloadPathArray() const
{
	TArray<FSoftObjectPath> PathArray;

	for (const TSoftObjectPtr<UObject>& PreloadAsset : PreloadAssetArray)
	{
		FSoftObjectPath SoftPath = PreloadAsset.ToSoftObjectPath();

		if (SoftPath.IsValid())
		{
			PathArray.AddUnique(SoftPath);
		}
	}

	for (const TSoftClassPtr<UObject>& PreloadClass : PreloadClassArray)
	{
		FSoftObjectPath SoftPath = PreloadClass.ToSoftObjectPath();

		if (SoftPath.IsValid())
		{
			PathArray.AddUnique(SoftPath);
		}
	}

	return PathArray;
}
