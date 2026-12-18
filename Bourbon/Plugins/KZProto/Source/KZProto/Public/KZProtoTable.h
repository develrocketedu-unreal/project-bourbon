#pragma once

#include "KZProto.h"
#include "KZProtoTable.generated.h"

class FStructOnScope;

UCLASS()
class KZPROTO_API UKZProtoTable final : public UObject
{
	GENERATED_BODY()

public:
	const UScriptStruct* GetRowStruct() const { return RowStruct; }

	int32 GetRowCount() const { return RowArray.Num(); }
	const FKZProto* GetRow(const int32 Index) const { return RowArray.IsValidIndex(Index) ? RowArray[Index] : nullptr; }

	virtual void Serialize(FArchive& Archive) override;

	virtual void GetPreloadDependencies(TArray<UObject*>& OutDependencyArray) override;
	virtual void FinishDestroy() override;
	static void AddReferencedObjects(UObject* InThis, FReferenceCollector& Collector);

#if WITH_EDITOR

	const FString& GetSourceBranch() const { return SourceBranch; }

	bool ReplaceRows(UScriptStruct* Type, const TArray<TSharedPtr<FStructOnScope>>& InRowArray, const FString& Branch);
	void SwapRows(UKZProtoTable& OtherTable);

	FSimpleMulticastDelegate OnRowsChanged;

#endif

private:
	FKZProto* AllocateRow();
	void ClearRowArray();

	UPROPERTY()
	TObjectPtr<UScriptStruct> RowStruct;

#if WITH_EDITORONLY_DATA

	UPROPERTY()
	FString SourceBranch;

#endif

	// Owns the initialized native structs. Pointers are never persisted.
	TArray<FKZProto*> RowArray;
};
