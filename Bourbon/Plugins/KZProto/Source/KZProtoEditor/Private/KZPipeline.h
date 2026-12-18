#pragma once

#include "KZWorkbook.h"

namespace KZ
{
	enum class EAction { Validate, Import, Resume };
	enum class EResult { Failed, Complete, BuildRequired };

	struct FSettings
	{
		FString Folder;
		FString Branch = TEXT("DEV");
		TArray<FString> FileArray;

		static FSettings Load();
		void Save() const;
		TArray<FString> Discover() const;
		static bool IsShared(const FString& File);
	};

	struct FColumn
	{
		int32 Index = 0;
		FString Name;
		FString Type;
		FString Comment;
		bool bArray = false;
	};

	struct FSchema
	{
		FString Name;
		FSheet Sheet;
		TArray<FColumn> ColumnArray;
		int32 Key = INDEX_NONE;
		TMap<int32, int32> RowByKeyMap;
	};

	struct FBook
	{
		FString Name;
		FString FileName;
		FSchema Main;
		TArray<FSchema> PartArray;
		FString Hash;

		FString PackageName() const { return FString::Printf(TEXT("/Game/Proto/PT_%s"), *Name); }
	};

	struct FBatch
	{
		FString Branch;
		TArray<FBook> BookArray;
		TMap<FString, FString> HeaderMap;
		TMap<FString, TMap<FString, uint8>> EnumMap;
		TMap<int32, FString> NumberMap;
	};

	EResult Run(const FSettings& Settings, EAction Action, FString& Message);
	bool EnsureRuntimeDependency(const FString& ModuleDir, const FString& Module, bool& bAdded, FString& ErrorMessage);
	bool CheckBranch(const FSettings& Settings, const FBatch& Batch, FString& Error);
	bool Import(const FBatch& Batch, FString& Error);
	FString CellLocation(const FString& File, const FSheet& Sheet, int32 Row, int32 Column);
	bool TryParseInteger(const FString& Text, int64& OutValue);
	bool TryParseBool(const FString& Text, bool& OutValue);
	bool TryParseDouble(const FString& Text, const bool bSingle, double& OutValue);
	bool SplitArray(const FString& Text, TArray<FString>& Items);
}
