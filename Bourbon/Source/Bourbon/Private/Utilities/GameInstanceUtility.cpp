#include "Utilities/GameInstanceUtility.h"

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
