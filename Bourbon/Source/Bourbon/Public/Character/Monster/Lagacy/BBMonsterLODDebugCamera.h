#pragma once

#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST

#include "CoreMinimal.h"
#include "SceneViewExtension.h"

class ABBBasicMonsterBase;
class UCanvas;

// 플레이 카메라의 몬스터 LOD 판정은 유지하고 게임 화면의 관찰 범위만 넓힌다.
class FBBMonsterLODDebugCamera final : public FWorldSceneViewExtension
{
public:
	// 지정한 월드의 로컬 플레이 화면에서 사용할 관찰 배율을 저장한다.
	FBBMonsterLODDebugCamera(const FAutoRegister& AutoRegister, UWorld* _World, float _ViewScale);

	// 이전 프레임의 참조가 남아 있어도 다음 화면부터 확대를 중지한다.
	void Deactivate();

	// 새 프레임의 판정 결과만 남기도록 위치와 수량을 초기화한다.
	void ResetMarkers();

	// 시야 밖의 메시 숨김 상태를 검사하고 숨겨진 몬스터의 월드 위치에 구를 그린다.
	void RecordMonster(const ABBBasicMonsterBase& Monster, bool bOffscreen);

	// 플레이 화면 경계와 상태별 수량, 메시 숨김 누락 경고를 그린다.
	void DrawOverlay(UCanvas* Canvas, APlayerController* PlayerController) const;

	// 플레이 카메라의 위치와 방향을 그대로 두고 최종 렌더 뷰의 투영 범위를 넓힌다.
	virtual void SetupView(FSceneViewFamily& ViewFamily, FSceneView& View) override;

private:
	// 로컬 플레이어의 게임 화면에만 관찰용 투영과 경계를 적용할 수 있는지 확인한다.
	static bool SupportsView(const FSceneView& View);

	float ViewScale;
	int32 InViewCount = 0;
	int32 HiddenCount = 0;
	TArray<FVector> UnhiddenLocations;
};

#endif
