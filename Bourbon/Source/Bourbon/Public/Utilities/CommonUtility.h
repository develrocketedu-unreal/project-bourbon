#pragma once

#include "CoreMinimal.h"
#include "Algo/RandomShuffle.h"
#include "UserInterface/ViewModels/Common/ConfirmationViewModel.h"
#include "Data/DataAssets/LevelProfileDataAsset.h"

class BOURBON_API FCommonUtility final
{
public:
	template <typename TElement>
	static bool TrySelectRandomElementArray(const TArray<TElement>& SourceArray, const int32 Count, TArray<TElement>& OutElementArray, FRandomStream& RandomStream);

	template <typename TActor>
	static TActor* SpawnActor(UWorld* World, const TSubclassOf<AActor> Class, const FVector& Location = FVector::ZeroVector, const FRotator& Rotation = FRotator::ZeroRotator, AActor* Owner = nullptr, const FActorSpawnParameters* InParam = nullptr);

	static bool TryOpenConfirmation(UWorld* World, const EConfirmationType ConfirmationType, FConfirmationResult::FDelegate ResultHandler);
};

template <typename T>
bool FCommonUtility::TrySelectRandomElementArray(const TArray<T>& SourceArray, const int32 Count, TArray<T>& OutElementArray, FRandomStream& RandomStream)
{
	if (Count < 0 || Count > SourceArray.Num())
	{
		return false;
	}

	TArray<T> SelectedArray = SourceArray;
	Algo::RandomShuffle(SelectedArray, RandomStream);

	SelectedArray.SetNum(Count);

	OutElementArray = MoveTemp(SelectedArray);

	return true;
}

template <typename TActor>
TActor* FCommonUtility::SpawnActor(UWorld* World, const TSubclassOf<AActor> Class, const FVector& Location, const FRotator& Rotation, AActor* Owner, const FActorSpawnParameters* InParam)
{
	if (!World || !Class)
	{
		return nullptr;
	}

	FActorSpawnParameters Param;

	if (InParam)
	{
		Param = *InParam;
	}
	else
	{
		Param.Owner = Owner;
		Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	}

	return World->SpawnActor<TActor>(Class, Location, Rotation, Param);
}