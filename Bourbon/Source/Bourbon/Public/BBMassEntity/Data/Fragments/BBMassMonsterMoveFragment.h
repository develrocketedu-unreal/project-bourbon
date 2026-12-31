#pragma once

#include "CoreMinimal.h"
#include "Mass/EntityElementTypes.h"
#include "UObject/ObjectKey.h"
#include "BBMassMonsterMoveFragment.generated.h"

class AActor;

// 추적 목표에 필요한 설정만 보관하고 속도와 조향 상태는 Mass가 관리한다.
USTRUCT()
struct BOURBON_API FBBMassMonsterMoveFragment : public FMassFragment
{
	GENERATED_BODY()

	// 스탯 행에서 읽은 추적 속도와 플레이어 중심까지의 정지 거리다.
	float MoveSpeed = 0.0f;
	float StopDistance = 0.0f;

	// 정지 직후 작은 위치 변화로 다시 추적을 시작하지 않게 한다.
	float ArrivalTolerance = 0.0f;

	// 재배치 거리와 소환 영역의 소유자만 보관하고 실제 탐색 설정은 매니저별로 공유한다.
	float RelocationDistance = 0.0f;
	TObjectKey<AActor> Spawner;
};
