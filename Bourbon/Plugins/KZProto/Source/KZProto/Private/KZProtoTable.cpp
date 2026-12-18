#include "KZProtoTable.h"
#include "UObject/StructOnScope.h"
#include "UObject/GCObject.h"

FKZProto* UKZProtoTable::AllocateRow()
{
	void* Memory = FMemory::Malloc(RowStruct->GetStructureSize(), RowStruct->GetMinAlignment());

	RowStruct->InitializeStruct(Memory);

	// Generated rows use single inheritance with FKZProto at offset zero.
	FKZProto* Row = static_cast<FKZProto*>(Memory);

	RowArray.Add(Row);

	return Row;
}

void UKZProtoTable::ClearRowArray()
{
	for (FKZProto* Row : RowArray)
	{
		RowStruct->DestroyStruct(Row);

		FMemory::Free(Row);
	}

	RowArray.Reset();
}

void UKZProtoTable::Serialize(FArchive& Archive)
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

	if (Archive.IsError() || Count < 0 || (Count > 0 && (!RowStruct || !RowStruct->IsChildOf(FKZProto::StaticStruct()))))
	{
		Archive.SetError();

		return;
	}

	for (int32 Index = 0; Index < Count && !Archive.IsError(); ++Index)
	{
		FKZProto* Row = Archive.IsLoading() ? AllocateRow() : RowArray[Index];

		RowStruct->SerializeItem(Archive, Row, nullptr);
	}
}

void UKZProtoTable::GetPreloadDependencies(TArray<UObject*>& OutDependencyArray)
{
	Super::GetPreloadDependencies(OutDependencyArray);

	if (RowStruct)
	{
		OutDependencyArray.Add(RowStruct);
	}
}

void UKZProtoTable::AddReferencedObjects(UObject* InThis, FReferenceCollector& Collector)
{
	UKZProtoTable* Table = CastChecked<UKZProtoTable>(InThis);

	if (Table->RowStruct)
	{
		for (FKZProto* Row : Table->RowArray)
		{
			Collector.AddPropertyReferencesWithStructARO(Table->RowStruct, Row, Table);
		}
	}

	Super::AddReferencedObjects(InThis, Collector);
}

void UKZProtoTable::FinishDestroy()
{
	ClearRowArray();

	Super::FinishDestroy();
}

#if WITH_EDITOR
bool UKZProtoTable::ReplaceRows(UScriptStruct* Type, const TArray<TSharedPtr<FStructOnScope>>& InRowArray, const FString& Branch)
{
	if (!Type || !Type->IsChildOf(FKZProto::StaticStruct()))
	{
		return false;
	}

	TSet<int32> NumberSet;

	for (const TSharedPtr<FStructOnScope>& Row : InRowArray)
	{
		if (!Row || !Row->IsValid() || Row->GetStruct() != Type)
		{
			return false;
		}

		const int32 Num = reinterpret_cast<const FKZProto*>(Row->GetStructMemory())->GetNum();

		if (NumberSet.Contains(Num))
		{
			return false;
		}

		NumberSet.Add(Num);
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

void UKZProtoTable::SwapRows(UKZProtoTable& OtherTable)
{
	Swap(RowStruct, OtherTable.RowStruct);
	Swap(RowArray, OtherTable.RowArray);
	Swap(SourceBranch, OtherTable.SourceBranch);

	OnRowsChanged.Broadcast();
}
#endif
