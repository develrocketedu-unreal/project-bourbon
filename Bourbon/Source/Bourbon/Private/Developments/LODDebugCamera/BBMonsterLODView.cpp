#include "Developments/LODDebugCamera/BBMonsterLODView.h"

#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "SceneView.h"
#include "Slate/SceneViewport.h"

// 월드의 각 로컬 플레이어에 대해 실제 플레이 화면의 시야를 구한다.
FBBMonsterLODView::FBBMonsterLODView(const UWorld& World)
{
	const UGameInstance* GameInstance = World.GetGameInstance();
	if (!GameInstance) return;

	// 화면 분할과 종횡비를 반영하고 렌더링 단계에서 바뀌는 관찰 배율은 제외한다.
	for (const ULocalPlayer* Player : GameInstance->GetLocalPlayers())
	{
		FSceneViewProjectionData Projection;
		if (!IsValid(Player) || !Player->ViewportClient || !Player->GetProjectionData(Player->ViewportClient->Viewport, Projection) || !Projection.IsValidViewRectangle())
		{
			// 화면 전환 중 어느 한 카메라라도 준비되지 않으면 몬스터를 숨기지 않는다.
			Views.Reset();
			return;
		}
		GetViewFrustumBounds(Views.AddDefaulted_GetRef(), Projection.ComputeViewProjectionMatrix(), true);
	}
}

// 모든 로컬 플레이어의 시야가 준비되어 판정할 수 있는지 확인한다.
bool FBBMonsterLODView::HasViews() const
{
	return !Views.IsEmpty();
}

// 경계 전체가 모든 플레이어의 시야를 벗어난 경우에만 화면 밖으로 판정한다.
bool FBBMonsterLODView::IsOffscreen(const FBox& Bounds) const
{
	if (!Bounds.IsValid || Views.IsEmpty()) return false;

	// 중심이 화면 밖이더라도 캡슐이나 메시 일부가 보이면 정상 표시를 유지한다.
	for (const FConvexVolume& View : Views)
	{
		if (View.IntersectBox(Bounds.GetCenter(), Bounds.GetExtent()))
			return false;
	}
	return true;
}
