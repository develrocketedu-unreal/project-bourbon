#pragma once

#include "CoreMinimal.h"

namespace BB
{
	struct FSheet
	{
		FString Name;
		TMap<int32, TMap<int32, FString>> RowMap;

		FString Cell(const int32 Row, const int32 Column) const;
		int32 Column(const int32 Row, const FString& Value) const;
	};

	bool ReadWorkbook(const FString& Path, TArray<FSheet>& SheetArray, FString& ErrorMessage);
}
