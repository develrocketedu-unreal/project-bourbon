#include "Utilities/KzLog.h"

#include "Engine/Engine.h"

DEFINE_LOG_CATEGORY(LogKz);

namespace KzLog
{
	namespace
	{
		void LogInner(const ELogVerbosity::Type Verbosity, const FString& Message)
		{
			switch (Verbosity)
			{
			case ELogVerbosity::Error:
				UE_LOG(LogKz, Error, TEXT("%s"), *Message);
				break;
			case ELogVerbosity::Warning:
				UE_LOG(LogKz, Warning, TEXT("%s"), *Message);
				break;
			case ELogVerbosity::Log:
				UE_LOG(LogKz, Log, TEXT("%s"), *Message);
				break;
			default:
				break;
			}
		}

		void ScreenLogInner(const FColor Color, const FString& Message, const int32 Key = -1, const float TimeToDisplay = 30.0f)
		{
			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(Key, TimeToDisplay, Color, Message);
			}
		}

		FString CreateLogInner(const FString& Message, const std::source_location& Location)
		{
			return FString::Printf(TEXT("%s [%s:%u]"),*Message,UTF8_TO_TCHAR(Location.file_name()),Location.line());
		}
	}
}

void KzLog::LogInfo(const FString& Message, const std::source_location& Location)
{
	LogInner(ELogVerbosity::Log,CreateLogInner(Message, Location));
}

void KzLog::LogWarning(const FString& Message, const std::source_location& Location)
{
	LogInner(ELogVerbosity::Warning,CreateLogInner(Message, Location));
}

void KzLog::LogError(const FString& Message, const std::source_location& Location)
{
	LogInner(ELogVerbosity::Error, CreateLogInner(Message, Location));
}

void KzLog::ScreenDebug(const FString& Message, const FColor Color, const int32 Key, const float TimeToDisplay)
{
	ScreenLogInner(Color,Message,Key,TimeToDisplay);
}

void KzLog::ClearScreenDebug(const int32 Key)
{
	if (GEngine && Key != -1)
	{
		GEngine->RemoveOnScreenDebugMessage(static_cast<uint64>(Key));
	}
}

void KzLog::ScreenLogInfo(const FString& Message, const FColor Color,const std::source_location& Location)
{
	const FString Text = CreateLogInner(Message, Location);

	ScreenLogInner(Color,FString::Printf(TEXT("[%s] %s "),TEXT("Info"),*Message));
	LogInner(ELogVerbosity::Log,Text);
}

void KzLog::ScreenLogWarning(const FString& Message, const FColor Color, const std::source_location& Location)
{
	const FString Text = CreateLogInner(Message, Location);

	ScreenLogInner(Color,FString::Printf(TEXT("[%s] %s "),TEXT("Warning"),*Message));
	LogInner(ELogVerbosity::Warning,Text);
}


void KzLog::ScreenLogError(const FString& Message, const FColor Color, const std::source_location& Location)
{
	const FString Text = CreateLogInner(Message, Location);

	ScreenLogInner(Color,FString::Printf(TEXT("[%s] %s "),TEXT("Error"),*Message));
	LogInner(ELogVerbosity::Error,Text);
}
