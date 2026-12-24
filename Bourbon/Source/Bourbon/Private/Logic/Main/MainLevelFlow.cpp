#include "Logic/Main/MainLevelFlow.h"

#include "Data/GameProfile/GameProfileSubsystem.h"
#include "Data/Tweak/BBTweakSubsystem.h"
#include "Data/Tweak/UserTweak.h"
#include "Utilities/GameInstanceUtility.h"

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

	UGameProfileSubsystem* ProfileSubsystem = GameInstanceUtility::GetSubsystem<UGameProfileSubsystem>(World);

	if (!ProfileSubsystem || !ProfileSubsystem->TryLoadGameProfile())
	{
		OnCompleted.ExecuteIfBound(false);

		return;
	}

#if !UE_BUILD_SHIPPING

	// Load Tweak
	const UBBTweakSubsystem* TweakSubsystem = GameInstanceUtility::GetSubsystem<UBBTweakSubsystem>(World);

	if (TweakSubsystem)
	{
		const FUserTweak* UserTweak = TweakSubsystem->Get<FUserTweak>();

		if (UserTweak)
		{
			ProfileSubsystem->ApplyTweak(UserTweak);
		}
	}

#endif

	const bool bSuccess = PlayNextLevel(IsTestPlay ? TestLevelProfile : NormalLevelProfile);

	OnCompleted.ExecuteIfBound(bSuccess);
}


