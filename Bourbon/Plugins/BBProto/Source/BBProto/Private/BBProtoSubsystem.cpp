#include "BBProtoSubsystem.h"
#include "BBProtoModule.h"
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"

void UBBProtoSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	TryLoad();
}

void UBBProtoSubsystem::Deinitialize()
{
	ProtoMap.Reset();
	TableMap.Reset();

	bLoaded = false;

	Super::Deinitialize();
}

bool UBBProtoSubsystem::TryReload()
{
	IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();

	FARFilter Filter;
	Filter.PackagePaths.Add(TEXT("/Game/Proto"));
	Filter.ClassPaths.Add(UBBProtoTable::StaticClass()->GetClassPathName());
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
		UBBProtoTable* ProtoTable = Cast<UBBProtoTable>(Asset.GetAsset());
		const UScriptStruct* ScriptType = ProtoTable ? ProtoTable->GetRowStruct() : nullptr;

		if (!ScriptType || !ScriptType->IsChildOf(FBBProto::StaticStruct()) || NewTableMap.Contains(ScriptType))
		{
			UE_LOG(LogBBProto, Error, TEXT("Invalid or duplicate table type: %s"), *Asset.GetObjectPathString());

			return false;
		}

		NewTableMap.Add(ScriptType, ProtoTable);

		for (int32 Index = 0; Index < ProtoTable->GetRowCount(); ++Index)
		{
			const FBBProto* ProtoRow = ProtoTable->GetRow(Index);

			if (!ProtoRow || NewRowMap.Contains(ProtoRow->GetId()))
			{
				UE_LOG(LogBBProto, Error, TEXT("Invalid or duplicate Id in %s, index %d"), *Asset.GetObjectPathString(), Index);

				return false;
			}

			NewRowMap.Add(ProtoRow->GetId(), FEntry { ScriptType, ProtoRow });
		}
	}

	TableMap = MoveTemp(NewTableMap);
	ProtoMap = MoveTemp(NewRowMap);

	bLoaded = true;

	return true;
}
