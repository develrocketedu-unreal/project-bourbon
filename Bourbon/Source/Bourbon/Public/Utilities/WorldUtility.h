#pragma once

#include "Engine/World.h"
#include "Framework/GameWorldSettings.h"
#include "Utilities/KzLog.h"

#include <source_location>

namespace WorldUtility
{
	template <typename TLevelFlow = ALevelFlow>
	TLevelFlow* GetLevelFlow(const UWorld* World, const bool ShowLog = true, const std::source_location& Location = std::source_location::current());
}

template <typename TLevelFlow>
TLevelFlow* WorldUtility::GetLevelFlow(const UWorld* World, const bool ShowLog, const std::source_location& Location)
{
	const AGameWorldSettings* WorldSettings = World ? Cast<AGameWorldSettings>(World->GetWorldSettings(false, false)) : nullptr;

	if (!IsValid(WorldSettings))
	{
		if (ShowLog)
		{
			KzLog::LogError(FString::Printf(TEXT("Cannot retrieve LevelFlow. GameWorldSettings is unavailable in %s."), *GetNameSafe(World)), Location);
		}

		return nullptr;
	}

	ALevelFlow* LevelFlow = WorldSettings->GetLevelFlow();
	TLevelFlow* TypedLevelFlow = IsValid(LevelFlow) ? Cast<TLevelFlow>(LevelFlow) : nullptr;

	if (!TypedLevelFlow && ShowLog)
	{
		KzLog::LogError(FString::Printf(TEXT("Expected %s in %s. Check LevelFlow on GameWorldSettings."), *GetNameSafe(TLevelFlow::StaticClass()), *GetNameSafe(World)), Location);
	}

	return TypedLevelFlow;
}
