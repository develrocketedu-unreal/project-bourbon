#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Framework/ProjectGameInstance.h"
#include "GameFramework/PlayerController.h"
#include "Utilities/KzLog.h"

#include <source_location>

class AHeroCharacter;
class UHeroConfigDataAsset;

namespace GameInstanceUtility
{
	template <typename TController>
	TController* GetFirstLocalPlayerController(const UWorld* World);

	template <typename TSubsystem>
	TSubsystem* GetSubsystem(UWorld* World, const bool ShowLog = true, const std::source_location& Location = std::source_location::current());

	template <typename TSubsystem>
	const TSubsystem* GetSubsystem(const UWorld* World, const bool ShowLog = true, const std::source_location& Location = std::source_location::current());

	UProjectGameInstance* GetProjectGameInstance(UWorld* World, const bool ShowLog = true, const std::source_location& Location = std::source_location::current());
	const UProjectGameInstance* GetProjectGameInstance(const UWorld* World, const bool ShowLog = true, const std::source_location& Location = std::source_location::current());

	const UConfigRegistryDataAsset* GetConfigRegistryDataAsset(const UWorld* World, const bool ShowLog = true, const std::source_location& Location = std::source_location::current());
	const UHeroConfigDataAsset* GetHeroConfigDataAsset(const UWorld* World, const bool ShowLog = true, const std::source_location& Location = std::source_location::current());
}

template <typename TController>
TController* GameInstanceUtility::GetFirstLocalPlayerController(const UWorld* World)
{
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;

	return GameInstance ? Cast<TController>(GameInstance->GetFirstLocalPlayerController()) : nullptr;
}

template <typename TSubsystem>
TSubsystem* GameInstanceUtility::GetSubsystem(UWorld* World, const bool ShowLog, const std::source_location& Location)
{
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	TSubsystem* Subsystem = GameInstance ? GameInstance->GetSubsystem<TSubsystem>() : nullptr;

	if (!Subsystem && ShowLog)
	{
		KzLog::LogError(FString::Printf(TEXT("%s is unavailable."), *GetNameSafe(TSubsystem::StaticClass())), Location);
	}

	return Subsystem;
}

template <typename TSubsystem>
const TSubsystem* GameInstanceUtility::GetSubsystem(const UWorld* World, const bool ShowLog, const std::source_location& Location)
{
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	const TSubsystem* Subsystem = GameInstance ? GameInstance->GetSubsystem<TSubsystem>() : nullptr;

	if (!Subsystem && ShowLog)
	{
		KzLog::LogError(FString::Printf(TEXT("%s is unavailable."), *GetNameSafe(TSubsystem::StaticClass())), Location);
	}

	return Subsystem;
}
