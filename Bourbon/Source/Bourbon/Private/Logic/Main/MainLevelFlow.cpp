#include "Logic/Main/MainLevelFlow.h"

#include "Data/GameProfile/GameProfileSubsystem.h"

AMainLevelFlow::AMainLevelFlow()
{
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;
}

void AMainLevelFlow::InitializeLevel(const FOnLevelInitialized OnCompleted)
{
	bool IsTestPlay = UseTestPlay;

	UWorld* World = GetWorld();

#if UE_BUILD_SHIPPING

	IsTestPlay = false;

#endif

	UGameProfileSubsystem* ProfileSubsystem = UGameProfileSubsystem::Get(World);

	if (!ProfileSubsystem || !ProfileSubsystem->TryLoadGameProfile())
	{
		OnCompleted.ExecuteIfBound(false);

		return;
	}

	const bool bSuccess = PlayNextLevel(IsTestPlay ? TestLevelProfile : NormalLevelProfile);

	OnCompleted.ExecuteIfBound(bSuccess);
}


