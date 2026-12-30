#include "BBMassEntity/Data/Config/BBMassMonsterSpawnArea.h"

// 반경과 탐색 높이가 올바를 때만 주변 소환을 허용한다.
bool FBBMassMonsterSpawnArea::IsValid() const
{
	if (!FMath::IsFinite(MinSpawnRadius) || !FMath::IsFinite(MaxSpawnRadius) || MinSpawnRadius < 0.0f || MaxSpawnRadius < MinSpawnRadius)
		return false;
	if (!FMath::IsFinite(GroundSearchHeight) || GroundSearchHeight <= 0.0f)
		return false;
	if (!FMath::IsFinite(SpawnClearance) || SpawnClearance < 0.0f)
		return false;
	return true;
}
