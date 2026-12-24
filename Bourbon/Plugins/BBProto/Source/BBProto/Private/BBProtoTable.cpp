#include "BBProtoTable.h"
#include "UObject/StructOnScope.h"
#include "UObject/GCObject.h"

FBBProto* UBBProtoTable::AllocateRow()
{
	void* Memory = FMemory::Malloc(RowStruct->GetStructureSize(), RowStruct->GetMinAlignment());

	RowStruct->InitializeStruct(Memory);

	// Generated rows use single inheritance with FBBProto at offset zero.
	FBBProto* Row = static_cast<FBBProto*>(Memory);

	RowArray.Add(Row);

	return Row;
}

void UBBProtoTable::ClearRowArray()
{
	for (FBBProto* Row : RowArray)
	{
		RowStruct->DestroyStruct(Row);

		FMemory::Free(Row);
	}

	RowArray.Reset();
}

void UBBProtoTable::Serialize(FArchive& Archive)
{
	if (Archive.IsLoading())
	{
		ClearRowArray();
	}

	Super::Serialize(Archive);

	if (HasAnyFlags(RF_ClassDefaultObject) || (!Archive.IsLoading() && !Archive.IsSaving() && !Archive.IsCountingMemory()))
	{
		return;
	}

	if (RowStruct)
	{
		RowStruct->ConditionalPreload();
	}

	int32 Count = RowArray.Num();

	Archive << Count;

	if (Archive.IsError() || Count < 0 || (Count > 0 && (!RowStruct || !RowStruct->IsChildOf(FBBProto::StaticStruct()))))
	{
		Archive.SetError();

		return;
	}

	for (int32 Index = 0; Index < Count && !Archive.IsError(); ++Index)
	{
		FBBProto* Row = Archive.IsLoading() ? AllocateRow() : RowArray[Index];

		RowStruct->SerializeItem(Archive, Row, nullptr);
	}
}

void UBBProtoTable::GetPreloadDependencies(TArray<UObject*>& OutDependencyArray)
{
	Super::GetPreloadDependencies(OutDependencyArray);

	if (RowStruct)
	{
		OutDependencyArray.Add(RowStruct);
	}
}

void UBBProtoTable::AddReferencedObjects(UObject* InThis, FReferenceCollector& Collector)
{
	UBBProtoTable* Table = CastChecked<UBBProtoTable>(InThis);

	if (Table->RowStruct)
	{
		for (FBBProto* Row : Table->RowArray)
		{
			Collector.AddPropertyReferencesWithStructARO(Table->RowStruct, Row, Table);
		}
	}

	Super::AddReferencedObjects(InThis, Collector);
}

void UBBProtoTable::FinishDestroy()
{
	ClearRowArray();

	Super::FinishDestroy();
}

#if WITH_EDITOR
bool UBBProtoTable::ReplaceRows(UScriptStruct* Type, const TArray<TSharedPtr<FStructOnScope>>& InRowArray, const FString& Branch)
{
	if (!Type || !Type->IsChildOf(FBBProto::StaticStruct()))
	{
		return false;
	}

	TSet<int32> IdSet;

	for (const TSharedPtr<FStructOnScope>& Row : InRowArray)
	{
		if (!Row || !Row->IsValid() || Row->GetStruct() != Type)
		{
			return false;
		}

		const int32 Id = reinterpret_cast<const FBBProto*>(Row->GetStructMemory())->GetId();

		if (IdSet.Contains(Id))
		{
			return false;
		}

		IdSet.Add(Id);
	}

	ClearRowArray();

	SourceBranch = Branch;
	RowStruct = Type;
	RowArray.Reserve(InRowArray.Num());

	for (const TSharedPtr<FStructOnScope>& Row : InRowArray)
	{
		Type->CopyScriptStruct(AllocateRow(), Row->GetStructMemory());
	}

	OnRowsChanged.Broadcast();

	return true;
}

void UBBProtoTable::SwapRows(UBBProtoTable& OtherTable)
{
	Swap(RowStruct, OtherTable.RowStruct);
	Swap(RowArray, OtherTable.RowArray);
	Swap(SourceBranch, OtherTable.SourceBranch);

	OnRowsChanged.Broadcast();
}
#endif
