#pragma once

#include "CoreMinimal.h"

class FObjectPostSaveContext;

class FResourceChangeTracker
{
public:
	void Start();
	void Stop();

private:
	void OnPackageSaved(const FString& Filename, UPackage* Package, FObjectPostSaveContext Context);
	void OnPackageDeleted(UPackage* Package);
	void CheckDeletedFiles();

	TSet<FString> PendingDeleteFileSet;
};
