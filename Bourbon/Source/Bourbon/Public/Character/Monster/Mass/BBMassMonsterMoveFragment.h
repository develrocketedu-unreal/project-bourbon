#pragma once

#include "CoreMinimal.h"
#include "Mass/EntityElementTypes.h"
#include "BBMassMonsterMoveFragment.generated.h"

// 일반 몬스터의 이동 상태를 관리한다.
USTRUCT()
struct BOURBON_API FBBMassMonsterMoveFragment : public FMassFragment
{
	GENERATED_BODY()
	
	// 3단계에서 연결할 표현 및 충돌용 액터
	TWeakObjectPtr<AActor> Body;

	// 기본 추적 설정
	float MoveSpeed = 0.0f;
	float StopDistance = 0.0f;

	// 돌진 설정
	float ChargeSpeed = 0.0f;
	float ChargeDistance = 0.0f;

	// 현재 이동 상태
	FVector Velocity = FVector::ZeroVector;

	// 돌진 진행 상태
	FVector ChargeDirection = FVector::ZeroVector;
	double RemainingChargeDistance = 0.0;

	// 공격 자리 예약 상태
	int32 ReservedSlotIndex = INDEX_NONE;
	int32 BlockedSlotIndex = INDEX_NONE;

	// 공격 자리 재탐색 및 정체 판단
	float SlotRetryRemaining = 0.0f;
	float SlotStallElapsed = 0.0f;
	double PreviousSlotDistance = 0.0;

	// 한 번의 돌진에서 중복 적중을 방지한다.
	bool bHasHitPlayer = false;
};