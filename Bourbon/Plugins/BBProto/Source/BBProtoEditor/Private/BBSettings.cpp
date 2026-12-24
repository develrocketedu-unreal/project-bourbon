#include "BBPipeline.h"
#include "HAL/FileManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"

namespace BB
{
static const TCHAR* SettingsSection = TEXT("BBProto");

bool FSettings::IsShared(const FString& File)
{
	const FString Base = FPaths::GetBaseFilename(File);

	return Base.Equals(TEXT("Branch"), ESearchCase::IgnoreCase) || Base.Equals(TEXT("Enum"), ESearchCase::IgnoreCase);
}

TArray<FString> FSettings::Discover() const
{
	TArray<FString> PathArray;

	if (!Folder.IsEmpty() && FPaths::DirectoryExists(Folder))
	{
		IFileManager::Get().FindFilesRecursive(PathArray, *Folder, TEXT("*.xls*"), true, false);
		PathArray.RemoveAll([](const FString& File)
		{
			return FPaths::GetCleanFilename(File).StartsWith(TEXT("~$")) ||
				(!File.EndsWith(TEXT(".xlsx"), ESearchCase::IgnoreCase) && !File.EndsWith(TEXT(".xlsm"), ESearchCase::IgnoreCase));
		});

		PathArray.Sort();
	}

	return PathArray;
}

FSettings FSettings::Load()
{
	FSettings Settings;
	Settings.Folder = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Documents/Protos"));
	const TCHAR* Section = GConfig->DoesSectionExist(SettingsSection, GEditorPerProjectIni)
		? SettingsSection : TEXT("KZProto");
	GConfig->GetString(Section, TEXT("Folder"), Settings.Folder, GEditorPerProjectIni);
	GConfig->GetString(Section, TEXT("Branch"), Settings.Branch, GEditorPerProjectIni);

	FPaths::NormalizeDirectoryName(Settings.Folder);
	TArray<FString> SelectedArray;

	if (GConfig->GetArray(Section, TEXT("SelectedFiles"), SelectedArray, GEditorPerProjectIni) > 0)
	{
		for (const FString& Relative : SelectedArray)
		{
			Settings.FileArray.Add(Settings.Folder / Relative);
		}
	}
	else
	{
		// Settings saved before file selection was supported used every workbook.
		Settings.FileArray = Settings.Discover();
	}

	return Settings;
}

void FSettings::Save() const
{
	TArray<FString> SelectedArray;

	for (FString File : FileArray)
	{
		FPaths::MakePathRelativeTo(File, *(Folder / TEXT("")));

		SelectedArray.Add(File);
	}

	GConfig->SetString(SettingsSection, TEXT("Folder"), *Folder, GEditorPerProjectIni);
	GConfig->SetString(SettingsSection, TEXT("Branch"), *Branch, GEditorPerProjectIni);
	GConfig->SetArray(SettingsSection, TEXT("SelectedFiles"), SelectedArray, GEditorPerProjectIni);
	GConfig->Flush(false, GEditorPerProjectIni);
}
}
