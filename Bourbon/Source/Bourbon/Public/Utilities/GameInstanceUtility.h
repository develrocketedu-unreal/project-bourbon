#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Framework/ProjectGameInstance.h"
#include "GameFramework/PlayerController.h"
#include "Utilities/KzLog.h"

#include <source_location>

class AHeroCharacter;
class UDropItemConfigDataAsset;
class UGameConfigDataAsset;
class UHeroConfigDataAsset;

namespace GameInstanceUtility
{
	template <typename TController>
	TController* GetFirstLocalPlayerController(const UWorld* World);

	AHeroCharacter* GetHeroCharacter(const UWorld* World, const bool ShowLog = true, const std::source_location& Location = std::source_location::current());

	UProjectGameInstance* GetProjectGameInstance(UWorld* World, const bool ShowLog = true, const std::source_location& Location = std::source_location::current());
	const UProjectGameInstance* GetProjectGameInstance(const UWorld* World, const bool ShowLog = true, const std::source_location& Location = std::source_location::current());

	const UConfigRegistryDataAsset* GetConfigRegistryDataAsset(const UWorld* World, const bool ShowLog = true, const std::source_location& Location = std::source_location::current());
	const UGameConfigDataAsset* GetGameConfigDataAsset(const UWorld* World, const bool ShowLog = true, const std::source_location& Location = std::source_location::current());
	const UHeroConfigDataAsset* GetHeroConfigDataAsset(const UWorld* World, const bool ShowLog = true, const std::source_location& Location = std::source_location::current());
	const UDropItemConfigDataAsset* GetDropItemConfigDataAsset(const UWorld* World, const bool ShowLog = true, const std::source_location& Location = std::source_location::current());
}

template <typename TController>
TController* GameInstanceUtility::GetFirstLocalPlayerController(const UWorld* World)
{
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;

	return GameInstance ? Cast<TController>(GameInstance->GetFirstLocalPlayerController()) : nullptr;
}
