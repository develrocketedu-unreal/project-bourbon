#include "Data/Tweak/BBTweakSubsystem.h"

#include "TweakLoader.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"

DEFINE_LOG_CATEGORY_STATIC(LogBBTweak, Log, All);

void UBBTweakSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const FString TweakDirectory = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("../Tweaks")));
	const FString CustomDirectory = FPaths::Combine(TweakDirectory, TEXT("Custom"));
	const FString SearchPattern = FPaths::Combine(TweakDirectory, TEXT("*.yaml"));

	TArray<FString> FileNameArray;
	IFileManager::Get().FindFiles(FileNameArray, *SearchPattern, true, false);
	FileNameArray.Sort();

	for (const FString& FileName : FileNameArray)
	{
		const FString CustomFileName = FString::Printf(TEXT("Custom%s"), *FileName);
		const FString SharedPath = FPaths::Combine(TweakDirectory, FileName);
		const FString CustomPath = FPaths::Combine(CustomDirectory, CustomFileName);

		const BBTweak::FRegistration* Loader = BBTweak::FRegistration::Find(FileName);

		if (!Loader)
		{
			UE_LOG(LogBBTweak, Warning, TEXT("No tweak type registered for %s"), *SharedPath);

			continue;
		}

		FString ErrorText;

		if (auto Value = Loader->Load(SharedPath, CustomPath, ErrorText))
		{
			TweakMap.Add(Loader->TypeKey, MoveTemp(Value));

			UE_LOG(LogBBTweak, Verbose, TEXT("Loaded %s as %s"), *FileName, Loader->TypeKey);
		}

		if (!ErrorText.IsEmpty())
		{
			UE_LOG(LogBBTweak, Warning, TEXT("%s"), *ErrorText);
		}
	}
}
