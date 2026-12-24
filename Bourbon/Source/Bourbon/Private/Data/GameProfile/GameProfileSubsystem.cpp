#include "Data/GameProfile/GameProfileSubsystem.h"

#include "Data/GameProfile/GameProfile.h"
#include "Kismet/GameplayStatics.h"
#include "Utilities/KzLog.h"

namespace
{
	const FString GameProfileSlotName = TEXT("GameProfile");

	constexpr int32 GameProfileUserIndex = 0;
}

bool UGameProfileSubsystem::TryCreateGameProfile()
{
	UGameProfile* NewProfile = NewObject<UGameProfile>(this);

	if (!TrySave(NewProfile))
	{
		return false;
	}

	CurrentProfile = NewProfile;

	return true;
}

bool UGameProfileSubsystem::TryLoadGameProfile()
{
	if (CurrentProfile)
	{
		return true;
	}

	if (!HasStoredProfile())
	{
		return TryCreateGameProfile();
	}

	USaveGame* SavedGame = UGameplayStatics::LoadGameFromSlot(GameProfileSlotName, GameProfileUserIndex);
	UGameProfile* LoadedProfile = Cast<UGameProfile>(SavedGame);

	if (!LoadedProfile)
	{
		KzLog::ScreenLogError(TEXT("Cannot read the game profile slot."));

		return false;
	}

	if (!LoadedProfile->GetPlayerId().IsValid())
	{
		KzLog::ScreenLogError(TEXT("Invalid player ID or gold balance in the game profile."));

		return false;
	}

	CurrentProfile = LoadedProfile;

	return true;
}

bool UGameProfileSubsystem::HasStoredProfile() const
{
	return CurrentProfile || UGameplayStatics::DoesSaveGameExist(GameProfileSlotName, GameProfileUserIndex);
}

bool UGameProfileSubsystem::TrySave(UGameProfile* Profile)
{
	if (!UGameplayStatics::SaveGameToSlot(Profile, GameProfileSlotName, GameProfileUserIndex))
	{
		KzLog::LogError(TEXT("Cannot save the game profile."));

		return false;
	}

	return true;
}

FGuid UGameProfileSubsystem::GetPlayerId() const
{
	return CurrentProfile ? CurrentProfile->GetPlayerId() : FGuid();
}

#if !UE_BUILD_SHIPPING
void UGameProfileSubsystem::ApplyTweak(const FUserTweak* UserTweak) const
{
	CurrentProfile->ApplyTweak(UserTweak);
}
#endif
