#include "Utilities/GameInstanceUtility.h"

#include "Data/DataAssets/ConfigRegistryDataAsset.h"

UProjectGameInstance* GameInstanceUtility::GetProjectGameInstance(UWorld* World, const bool ShowLog, const std::source_location& Location)
{
	UProjectGameInstance* GameInstance = Cast<UProjectGameInstance>(World->GetGameInstance());

	if (!GameInstance && ShowLog)
	{
		KzLog::LogError(TEXT("ProjectGameInstance is unavailable."), Location);
	}

	return GameInstance;
}

const UProjectGameInstance* GameInstanceUtility::GetProjectGameInstance(const UWorld* World, const bool ShowLog, const std::source_location& Location)
{
	const UProjectGameInstance* GameInstance = Cast<const UProjectGameInstance>(World->GetGameInstance());

	if (!GameInstance && ShowLog)
	{
		KzLog::LogError(TEXT("ProjectGameInstance is unavailable."), Location);
	}

	return GameInstance;
}

const UConfigRegistryDataAsset* GameInstanceUtility::GetConfigRegistryDataAsset(const UWorld* World, const bool ShowLog, const std::source_location& Location)
{
	if (!World)
	{
		if (ShowLog)
		{
			KzLog::LogError(TEXT("Cannot retrieve ConfigRegistryDataAsset. World is unavailable."), Location);
		}

		return nullptr;
	}

	const UProjectGameInstance* GameInstance = GetProjectGameInstance(World, ShowLog, Location);

	if (!GameInstance)
	{
		return nullptr;
	}

	const UConfigRegistryDataAsset* RegistryDataAsset = GameInstance->GetConfigRegistryDataAsset();

	if (!RegistryDataAsset && ShowLog)
	{
		KzLog::LogError(TEXT("ConfigRegistryDataAsset is unavailable."), Location);
	}

	return RegistryDataAsset;
}

const UHeroConfigDataAsset* GameInstanceUtility::GetHeroConfigDataAsset(const UWorld* World, const bool ShowLog, const std::source_location& Location)
{
	const UConfigRegistryDataAsset* RegistryDataAsset = GetConfigRegistryDataAsset(World, ShowLog, Location);

	if (!RegistryDataAsset)
	{
		return nullptr;
	}

	const UHeroConfigDataAsset* HeroConfigDataAsset = RegistryDataAsset->GetHeroConfigDataAsset();

	if (!HeroConfigDataAsset && ShowLog)
	{
		KzLog::LogError(FString::Printf(TEXT("HeroConfigDataAsset is not assigned on %s."), *RegistryDataAsset->GetName()), Location);
	}

	return HeroConfigDataAsset;
}
