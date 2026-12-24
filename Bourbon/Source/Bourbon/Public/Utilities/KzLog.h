#pragma once
#include "CoreMinimal.h"

#include <source_location>

DECLARE_LOG_CATEGORY_EXTERN(LogKz, Log, All);

namespace KzLog
{
	void LogInfo(const FString& Message, const std::source_location& Location = std::source_location::current());
	void LogWarning(const FString& Message, const std::source_location& Location = std::source_location::current());
	void LogError(const FString& Message, const std::source_location& Location = std::source_location::current());

	template <typename... TArgs>
	void LogInfo(UE::Core::TCheckedFormatString<FString::FmtCharType, TArgs...> Format, TArgs... Arguments)
	{
		LogInfo(FString::Printf(Format, Arguments...), std::source_location::current());
	}

	template <typename... TArgs>
	void LogWarning(UE::Core::TCheckedFormatString<FString::FmtCharType, TArgs...> Format, TArgs... Arguments)
	{
		LogWarning(FString::Printf(Format, Arguments...), std::source_location::current());
	}

	template <typename... TArgs>
	void LogError(UE::Core::TCheckedFormatString<FString::FmtCharType, TArgs...> Format, TArgs... Arguments)
	{
		LogError(FString::Printf(Format, Arguments...), std::source_location::current());
	}

	void ScreenLogInfo(const FString& Message, const FColor Color = FColor::White, const std::source_location& Location = std::source_location::current());
	void ScreenLogWarning(const FString& Message, const FColor Color = FColor::Yellow, const std::source_location& Location = std::source_location::current());
	void ScreenLogError(const FString& Message, const FColor Color = FColor::Red, const std::source_location& Location = std::source_location::current());
	
	template <typename... TArgs>
	void ScreenLogInfo(UE::Core::TCheckedFormatString<FString::FmtCharType, TArgs...> Format, TArgs... Arguments)
	{
		ScreenLogInfo(FString::Printf(Format, Arguments...), FColor::White, std::source_location::current());
	}

	template <typename... TArgs>
	void ScreenLogWarning(UE::Core::TCheckedFormatString<FString::FmtCharType, TArgs...> Format, TArgs... Arguments)
	{
		ScreenLogWarning(FString::Printf(Format, Arguments...), FColor::Yellow, std::source_location::current());
	}

	template <typename... TArgs>
	void ScreenLogError(UE::Core::TCheckedFormatString<FString::FmtCharType, TArgs...> Format, TArgs... Arguments)
	{
		ScreenLogError(FString::Printf(Format, Arguments...), FColor::Red, std::source_location::current());
	}

	template <typename TEnum>
	void NotSupportedLog(const TEnum Value, const std::source_location& Location = std::source_location::current())
	{
		const UEnum* Enum = StaticEnum<TEnum>();

		if (!Enum)
		{
			return;
		}

		const FString ValueName = Enum->GetNameStringByValue(static_cast<int64>(Value));
		const FString EnumName = Enum->GetName();

		LogError(FString::Printf(TEXT("%s is not supported in %s."), *ValueName, *EnumName), Location);
	}

	BOURBON_API void ScreenDebug(const FString& Message, const FColor Color, const int32 Key = 0, const float TimeToDisplay = MAX_flt);
	BOURBON_API void ClearScreenDebug(int32 Key);
}
