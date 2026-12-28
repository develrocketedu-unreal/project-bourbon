#include "Widget/WidgetRegistryRefresher.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Data/DataAssets/WidgetRegistryDataAsset.h"
#include "Engine/Blueprint.h"
#include "FileHelpers.h"
#include "Misc/MessageDialog.h"
#include "Modules/ModuleManager.h"
#include "RegistryAsset.h"
#include "ScopedTransaction.h"

#define LOCTEXT_NAMESPACE "BourbonEditorWidgetRegistry"

namespace BourbonEditorWidgetRegistry
{
	static constexpr const TCHAR* RegistryName = TEXT("DA_WidgetRegistry");

	void Refresh()
	{
		const FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));

		TArray<FAssetData> AssetArray;
		if (!AssetRegistryModule.Get().GetAssetsByPath(FName(TEXT("/Game/Blueprints/Widgets")), AssetArray, true))
		{
			FMessageDialog::Open(EAppMsgType::Ok, LOCTEXT("WidgetSearchFailed", "Could not search /Game/Blueprints/Widgets for widget Blueprints."));

			return;
		}

		TMap<UClass*, TArray<TSoftClassPtr<UBaseWidget>>> WidgetClassesByTypeMap;
		for (const FAssetData& Asset : AssetArray)
		{
			if (!Asset.AssetName.ToString().StartsWith(TEXT("WBP_")))
			{
				continue;
			}

			const UBlueprint* Blueprint = Cast<UBlueprint>(Asset.GetAsset());

			if (!IsValid(Blueprint) || !IsValid(Blueprint->GeneratedClass) || !IsValid(Blueprint->ParentClass) || !Blueprint->GeneratedClass->IsChildOf(UBaseWidget::StaticClass()))
			{
				continue;
			}

			if (Blueprint->ParentClass->HasMetaData(TEXT("SkipWidgetRegistry")))
			{
				continue;
			}

			WidgetClassesByTypeMap.FindOrAdd(Blueprint->ParentClass).Add(TSoftClassPtr<UBaseWidget>(Blueprint->GeneratedClass));
		}

		UWidgetRegistryDataAsset* Registry = BourbonEditorRegistry::Load<UWidgetRegistryDataAsset>(RegistryName);
		if (!Registry)
		{
			if (WidgetClassesByTypeMap.IsEmpty())
			{
				FMessageDialog::Open(EAppMsgType::Ok, LOCTEXT("NoWidgetBlueprints", "No WBP_ Blueprints derived from BaseWidget were found in /Game/Blueprints/Widgets."));
				return;
			}

			Registry = BourbonEditorRegistry::Create<UWidgetRegistryDataAsset>(RegistryName);
			if (!Registry)
			{
				FMessageDialog::Open(EAppMsgType::Ok, LOCTEXT("RegistryCreateFailed", "Could not create DA_WidgetRegistry."));
				return;
			}
		}

		const TArray<FWidgetRegistryEntry>& EntryArray = Registry->GetWidgetArray();
		const int32 ExistingEntryCount = EntryArray.Num();
		TSet<const UClass*> RegisteredTypes;
		for (const FWidgetRegistryEntry& Entry : EntryArray)
		{
			RegisteredTypes.Add(Entry.GetWidgetType().Get());
		}

		TArray<FString> ProblemArray;
		int32 UpdatedCount = 0;
		int32 AddedCount = 0;
		int32 UnchangedCount = 0;
		int32 SkippedCount = 0;
		FScopedTransaction Transaction(LOCTEXT("RefreshWidgetRegistryTransaction", "Refresh Widget Registry"));

		for (int32 Index = 0; Index < ExistingEntryCount; ++Index)
		{
			const UClass* WidgetType = EntryArray[Index].GetWidgetType().Get();
			const TArray<TSoftClassPtr<UBaseWidget>>* Matches = WidgetType ? WidgetClassesByTypeMap.Find(WidgetType) : nullptr;

			if (!Matches || Matches->Num() != 1)
			{
				++SkippedCount;
				ProblemArray.Add(FString::Printf(TEXT("%s: found %d matching WBP assets; exactly one is required."), *GetNameSafe(WidgetType), Matches ? Matches->Num() : 0));

				continue;
			}

			if (Registry->UpdateWidgetClass(Index, (*Matches)[0]))
			{
				++UpdatedCount;
			}
			else
			{
				++UnchangedCount;
			}
		}

		for (const TPair<UClass*, TArray<TSoftClassPtr<UBaseWidget>>>& Candidate : WidgetClassesByTypeMap)
		{
			if (RegisteredTypes.Contains(Candidate.Key))
			{
				continue;
			}

			if (Candidate.Value.Num() != 1)
			{
				++SkippedCount;
				ProblemArray.Add(FString::Printf(TEXT("%s: found %d matching WBP assets; exactly one is required."), *GetNameSafe(Candidate.Key), Candidate.Value.Num()));
				continue;
			}

			if (Registry->AddWidgetClass(Candidate.Key, Candidate.Value[0]))
			{
				++AddedCount;
			}
		}

		bool IsSaved = true;

		if (UpdatedCount == 0 && AddedCount == 0)
		{
			Transaction.Cancel();
		}
		else
		{
			TArray<UPackage*> PackagesToSaveArray;
			PackagesToSaveArray.Add(Registry->GetOutermost());

			IsSaved = UEditorLoadingAndSavingUtils::SavePackages(PackagesToSaveArray, true);
		}

		FString Message = FString::Printf(TEXT("Checked %d existing registrations.\n\nPaths already correct: %d\nPaths updated: %d\nNew widgets registered: %d\nEntries skipped: %d"), ExistingEntryCount, UnchangedCount, UpdatedCount, AddedCount, SkippedCount);

		if (UpdatedCount == 0 && AddedCount == 0 && SkippedCount == 0)
		{
			Message += TEXT("\n\nAll widget paths are already registered and correct. No changes were saved.");
		}
		else if (UpdatedCount > 0 || AddedCount > 0)
		{
			Message += IsSaved ? TEXT("\n\nChanges were saved to DA_WidgetRegistry.") : TEXT("\n\nChanges were made in memory, but DA_WidgetRegistry could not be saved.");
		}

		if (!ProblemArray.IsEmpty())
		{
			Message += TEXT("\n\nSkipped entries:\n") + FString::Join(ProblemArray, TEXT("\n"));
		}

		FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Message));
	}
}

#undef LOCTEXT_NAMESPACE
