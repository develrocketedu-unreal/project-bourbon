#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Mass/EntityElementTypes.h"
#include "BBMassMonsterCollisionFragment.generated.h"

// 표현의 유무와 무관하게 월드 충돌 및 피격 판정에 사용할 캡슐 정보를 보관한다.
USTRUCT()
struct BOURBON_API FBBMassMonsterCollisionFragment : public FMassFragment
{
	GENERATED_BODY()

	float Radius = 0.0f;
	float HalfHeight = 0.0f;
	ECollisionChannel Channel = ECC_WorldStatic;
	FCollisionResponseContainer Responses;

	// 몬스터의 위치는 발이 아닌 캡슐 중심이며 선분 반경이 0이면 선으로 판정한다.
	bool IntersectsSweep(const FTransform& Transform, const FVector& Start, const FVector& End, double SweepRadius) const;
};
