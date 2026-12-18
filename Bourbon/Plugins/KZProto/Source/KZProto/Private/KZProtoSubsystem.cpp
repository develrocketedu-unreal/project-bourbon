#include "KZProtoSubsystem.h"
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"

DEFINE_LOG_CATEGORY_STATIC(LogKZProtoTables, Log, All);

void UKZProtoSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	TryLoad();
}

void UKZProtoSubsystem::Deinitialize()
{
	ProtoMap.Reset();
	TableMap.Reset();
	bLoaded = false;

	Super::Deinitialize();
}

bool UKZProtoSubsystem::TryReload()
{
	IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();

	FARFilter Filter;
	Filter.PackagePaths.Add(TEXT("/Game/Proto"));
	Filter.ClassPaths.Add(UKZProtoTable::StaticClass()->GetClassPathName());
	Filter.bRecursivePaths = true;

#if WITH_EDITOR

	Registry.ScanPathsSynchronous({ TEXT("/Game/Proto") });

#endif

	TArray<FAssetData> AssetArray;

	if (!Registry.GetAssets(Filter, AssetArray) || AssetArray.IsEmpty())
	{
		return false;
	}

	// Keep the previous index intact until every table passes validation.
	decltype(TableMap) NewTableMap;
	decltype(ProtoMap) NewRowMap;

	for (const FAssetData& Asset : AssetArray)
	{
		UKZProtoTable* ProtoTable = Cast<UKZProtoTable>(Asset.GetAsset());
		const UScriptStruct* ScriptType = ProtoTable ? ProtoTable->GetRowStruct() : nullptr;

		if (!ScriptType || !ScriptType->IsChildOf(FKZProto::StaticStruct()) || NewTableMap.Contains(ScriptType))
		{
			UE_LOG(LogKZProtoTables, Error, TEXT("Invalid or duplicate table type: %s"), *Asset.GetObjectPathString());

			return false;
		}

		NewTableMap.Add(ScriptType, ProtoTable);

		for (int32 Index = 0; Index < ProtoTable->GetRowCount(); ++Index)
		{
			const FKZProto* ProtoRow = ProtoTable->GetRow(Index);

			if (!ProtoRow || NewRowMap.Contains(ProtoRow->GetNum()))
			{
				UE_LOG(LogKZProtoTables, Error, TEXT("Invalid or duplicate Num in %s, index %d"), *Asset.GetObjectPathString(), Index);

				return false;
			}

			NewRowMap.Add(ProtoRow->GetNum(), FEntry{ ScriptType, ProtoRow });
		}
	}

	TableMap = MoveTemp(NewTableMap);
	ProtoMap = MoveTemp(NewRowMap);

	bLoaded = true;

	return true;
}
