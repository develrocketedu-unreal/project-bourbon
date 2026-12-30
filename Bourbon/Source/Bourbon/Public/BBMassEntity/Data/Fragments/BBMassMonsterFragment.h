#pragma once

#include "CoreMinimal.h"
#include "Mass/EntityElementTypes.h"
#include "BBMassMonsterFragment.generated.h"

// 일반 몬스터의 전투 상태를 관리한다.
USTRUCT()
struct BOURBON_API FBBMassMonsterFragment : public FMassFragment
{
	GENERATED_BODY()
	//몬스터 스탯 태이블 행번호
	int32 StatsId = INDEX_NONE;
	
	// 전투 능력치
	float MaxHealth = 0.f;
	float CurrentHealth = 0.f;
	float AttackPower = 0.f;
	int32 DropExperience = 0;
	
	// 공격 권한 및 회수 대기 상태
	bool bHasAttackTicket=false;
	bool bPendingDespawn=false;
};
