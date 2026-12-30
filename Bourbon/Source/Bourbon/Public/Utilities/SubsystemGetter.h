#pragma once

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Subsystems/WorldSubsystem.h"
#include "Utilities/KzLog.h"

#include <source_location>
#include <type_traits>

namespace SubsystemGetter
{
	template <typename TSubsystem>
	TSubsystem* Resolve(const UWorld* World, const bool ShowLog, const std::source_location& Location)
	{
		TSubsystem* Subsystem = nullptr;

		if constexpr (std::is_base_of_v<UGameInstanceSubsystem, TSubsystem>)
		{
			Subsystem = UGameInstance::GetSubsystem<TSubsystem>(World ? World->GetGameInstance() : nullptr);
		}
		else
		{
			static_assert(std::is_base_of_v<UWorldSubsystem, TSubsystem>, "Expected a GameInstance or World subsystem.");

			Subsystem = UWorld::GetSubsystem<TSubsystem>(World);
		}

		if (!Subsystem && ShowLog)
		{
			KzLog::LogError(FString::Printf(TEXT("%s is unavailable in %s."), *GetNameSafe(TSubsystem::StaticClass()), *GetNameSafe(World)), Location);
		}

		return Subsystem;
	}
}

#define SUBSYSTEM_GETTER() \
	static ThisClass* Get(const UWorld* World, const bool ShowLog = true, const std::source_location& Location = std::source_location::current()) \
	{ \
		return SubsystemGetter::Resolve<ThisClass>(World, ShowLog, Location); \
	}
