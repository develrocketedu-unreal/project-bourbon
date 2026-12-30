#pragma once

#include "CoreMinimal.h"
#include "BBMassInitialSpawn.generated.h"

// 플레이어가 준비되면 항목 하나를 주변 일괄 소환 요청 하나로 처리한다.
USTRUCT(BlueprintType)
struct BOURBON_API FBBMassInitialSpawn
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn", meta = (ClampMin = "1"))
	int32 StatsId = 200000;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn", meta = (ClampMin = "0"))
	int32 SpawnCount = 1;
};
