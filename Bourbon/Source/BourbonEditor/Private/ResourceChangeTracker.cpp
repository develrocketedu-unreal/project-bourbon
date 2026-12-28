#include "ResourceChangeTracker.h"

#include "Editor.h"
#include "HAL/FileManager.h"
#include "ISourceControlModule.h"
#include "ISourceControlProvider.h"
#include "Misc/CoreDelegates.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "SourceControlProviders.h"
#include "UObject/ObjectSaveContext.h"
#include "UObject/Package.h"

DEFINE_LOG_CATEGORY_STATIC(LogResourceChanges, Log, All);

namespace
{
	bool IsProjectResource(const FString& Filename)
	{
		return FPackageName::IsPackageFilename(Filename) && FPaths::IsUnderDirectory(Filename, FPaths::ProjectContentDir());
	}

	void RecordResourceChange()
	{
		const ISourceControlProvider& Provider = ISourceControlModule::Get().GetProvider();

		if (Provider.GetName() != SourceControlProviders::GetPerforceProviderName())
		{
			UE_LOG(LogResourceChanges, Warning, TEXT("Cannot record resource change without a Perforce account."));

			return;
		}

		const FString UserName = Provider.GetStatus().FindRef(ISourceControlProvider::EStatus::User);

		if (UserName.IsEmpty() || FPaths::MakeValidFileName(UserName) != UserName)
		{
			UE_LOG(LogResourceChanges, Warning, TEXT("Cannot record resource change. Check the Perforce user name."));

			return;
		}

		const FString Directory = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT(".."), TEXT("ResourceChanges")));
		const FString MarkerPath = FPaths::Combine(Directory, FString::Printf(TEXT("%s.txt"), *UserName));
		const FString ChangeId = FString::Printf(TEXT("%s\n"), *FGuid::NewGuid().ToString(EGuidFormats::Digits));

		if (!IFileManager::Get().MakeDirectory(*Directory, true) || !FFileHelper::SaveStringToFile(ChangeId, *MarkerPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
		{
			UE_LOG(LogResourceChanges, Error, TEXT("Could not write resource change marker %s"), *MarkerPath);
		}
	}
}

void FResourceChangeTracker::Start()
{
	UPackage::PackageSavedWithContextEvent.AddRaw(this, &FResourceChangeTracker::OnPackageSaved);

	FEditorDelegates::OnPackageDeleted.AddRaw(this, &FResourceChangeTracker::OnPackageDeleted);
}

void FResourceChangeTracker::Stop()
{
	UPackage::PackageSavedWithContextEvent.RemoveAll(this);
	FEditorDelegates::OnPackageDeleted.RemoveAll(this);

	CheckDeletedFiles();
}

// ReSharper disable once CppMemberFunctionMayBeStatic
// ReSharper disable once CppPassValueParameterByConstReference
void FResourceChangeTracker::OnPackageSaved(const FString& Filename, UPackage*, FObjectPostSaveContext Context)
{
	if (Context.SaveSucceeded() && !Context.IsFromAutoSave() && !Context.IsProceduralSave() && !Context.IsCooking() && IsProjectResource(Filename))
	{
		RecordResourceChange();
	}
}

// ReSharper disable once CppParameterMayBeConstPtrOrRef
void FResourceChangeTracker::OnPackageDeleted(UPackage* Package)
{
	// Unreal broadcasts before attempting the disk or Perforce delete.
	FString Filename;

	if (!FPackageName::DoesPackageExist(Package->GetName(), &Filename) || !IsProjectResource(Filename))
	{
		return;
	}

	if (PendingDeleteFileSet.IsEmpty())
	{
		FCoreDelegates::OnEndFrame.AddRaw(this, &FResourceChangeTracker::CheckDeletedFiles);
	}

	PendingDeleteFileSet.Add(Filename);
}

void FResourceChangeTracker::CheckDeletedFiles()
{
	FCoreDelegates::OnEndFrame.RemoveAll(this);

	for (const FString& Filename : PendingDeleteFileSet)
	{
		if (!IFileManager::Get().FileExists(*Filename))
		{
			RecordResourceChange();

			break;
		}
	}

	PendingDeleteFileSet.Reset();
}
