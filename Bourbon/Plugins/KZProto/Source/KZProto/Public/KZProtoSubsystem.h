#pragma once

#include "KZProtoTable.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "KZProtoSubsystem.generated.h"

UCLASS()
class KZPROTO_API UKZProtoSubsystem final : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	bool IsLoaded() const { return bLoaded; }
	bool TryLoad() { return bLoaded || TryReload(); }
	bool TryReload();

	// Returned rows are borrowed until reload or game instance shutdown.
	template<typename T>
	const T* Get(const int32 Num) const
	{
		static_assert(std::is_base_of_v<FKZProto, T>);

		const FEntry* Entry = ProtoMap.Find(Num);

		return Entry && Entry->Type->IsChildOf(T::StaticStruct()) ? static_cast<const T*>(Entry->Row) : nullptr;
	}

	template<typename T>
	TArray<const T*> GetAll() const
	{
		static_assert(std::is_base_of_v<FKZProto, T>);

		TArray<const T*> ResultArray;

		for (const auto& Pair : TableMap)
		{
			if (!Pair.Key->IsChildOf(T::StaticStruct()))
			{
				continue;
			}

			const UKZProtoTable* Table = Pair.Value.Get();

			for (int32 Index = 0; Index < Table->GetRowCount(); ++Index)
			{
				ResultArray.Add(static_cast<const T*>(Table->GetRow(Index)));
			}
		}

		return ResultArray;
	}

	template<typename T>
	int32 GetCount() const
	{
		static_assert(std::is_base_of_v<FKZProto, T>);

		int32 Count = 0;

		for (const auto& Pair : TableMap)
		{
			if (Pair.Key->IsChildOf(T::StaticStruct()))
			{
				Count += Pair.Value->GetRowCount();
			}
		}

		return Count;
	}

	template<typename T>
	bool Contains(const int32 Num) const { return Get<T>(Num) != nullptr; }
	bool Contains(const int32 Num) const { return ProtoMap.Contains(Num); }

private:
	struct FEntry
	{
		const UScriptStruct* Type;
		const FKZProto* Row;
	};

	UPROPERTY(Transient)
	TMap<const UScriptStruct*, TObjectPtr<UKZProtoTable>> TableMap;

	TMap<int32, FEntry> ProtoMap;
	bool bLoaded = false;
};
