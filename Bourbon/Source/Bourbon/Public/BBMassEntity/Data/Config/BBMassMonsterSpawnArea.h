#pragma once

#include "CoreMinimal.h"

// 같은 몬스터를 쓰더라도 요청자마다 다른 소환 영역을 지정할 수 있다.
struct BOURBON_API FBBMassMonsterSpawnArea
{
	float MinSpawnRadius;
	float MaxSpawnRadius;
	float GroundSearchHeight;
	float SpawnClearance;
	int32 MaxSpawnAttempts;

	// 반경과 탐색 높이가 올바를 때만 주변 소환을 허용한다.
	bool IsValid() const;
};
