#pragma once

#include "CoreMinimal.h"
#include "ConvexVolume.h"

// 관찰용 화면 확대를 적용하기 전의 로컬 플레이어 시야를 모아 몬스터 경계를 검사한다.
struct FBBMonsterLODView
{
	// 월드의 각 로컬 플레이어에 대해 실제 플레이 화면의 시야를 구한다.
	explicit FBBMonsterLODView(const UWorld& World);

	// 모든 로컬 플레이어의 시야가 준비되어 판정할 수 있는지 확인한다.
	bool HasViews() const;

	// 경계 전체가 모든 플레이어의 시야를 벗어난 경우에만 화면 밖으로 판정한다.
	bool IsOffscreen(const FBox& Bounds) const;

private:
	TArray<FConvexVolume, TInlineAllocator<1>> Views;
};
