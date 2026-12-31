#pragma once

#include "BBProtoTable.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include <source_location>
#include "BBProtoSubsystem.generated.h"

UCLASS()
class BBPROTO_API UBBProtoSubsystem final : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UBBProtoSubsystem* Get(const UWorld* World, bool ShowLog = true, const std::source_location& Location = std::source_location::current());

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	bool IsLoaded() const { return bLoaded; }
	bool TryLoad() { return bLoaded || TryReload(); }
	bool TryReload();

	// Returned rows are borrowed until reload or game instance shutdown.
	template<typename TProto>
	const TProto* Get(const int32 Id) const
	{
		static_assert(std::is_base_of_v<FBBProto, TProto>);

		const FEntry* Entry = ProtoMap.Find(Id);

		return Entry && Entry->GetScriptType()->IsChildOf(TProto::StaticStruct()) ? static_cast<const TProto*>(Entry->GetPrt()) : nullptr;
	}

	template<typename TProto>
	TArray<const TProto*> GetAll() const
	{
		static_assert(std::is_base_of_v<FBBProto, TProto>);

		TArray<const TProto*> ResultPrtArray;

		for (const auto& Pair : TableMap)
		{
			if (!Pair.Key->IsChildOf(TProto::StaticStruct()))
			{
				continue;
			}

			const UBBProtoTable* ProtoTable = Pair.Value.Get();

			for (int32 Index = 0; Index < ProtoTable->GetRowCount(); ++Index)
			{
				ResultPrtArray.Add(static_cast<const TProto*>(ProtoTable->GetRow(Index)));
			}
		}

		return ResultPrtArray;
	}

	template<typename T>
	int32 GetCount() const
	{
		static_assert(std::is_base_of_v<FBBProto, T>);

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
	bool Contains(const int32 Id) const { return Get<T>(Id) != nullptr; }
	bool Contains(const int32 Id) const { return ProtoMap.Contains(Id); }

private:
	struct FEntry
	{
	public:
		FEntry(const UScriptStruct* InScriptType, const FBBProto* InProto)
		{
			Proto = InProto;
			ScriptType = InScriptType;
		}

		const FBBProto* GetPrt() const { return Proto; }
		const UScriptStruct* GetScriptType() const { return ScriptType; }

	private:
		const UScriptStruct* ScriptType;
		const FBBProto* Proto;
	};

	UPROPERTY(Transient)
	TMap<const UScriptStruct*, TObjectPtr<UBBProtoTable>> TableMap;

	TMap<int32, FEntry> ProtoMap;
	bool bLoaded = false;
};
