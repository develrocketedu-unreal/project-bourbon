#include "Character/Monster/Lagacy/BBMonsterLODDebugCamera.h"

#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST

#include "Character/Monster/Lagacy/BBBasicMonsterBase.h"
#include "Components/MeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "SceneInterface.h"
#include "SceneView.h"
#include "Slate/SceneViewport.h"
#include "StereoRendering.h"

// 잘못된 배율은 원래 시야로 대체하고 확장의 적용 범위를 현재 월드로 한정한다.
FBBMonsterLODDebugCamera::FBBMonsterLODDebugCamera(const FAutoRegister& AutoRegister, UWorld* _World, float _ViewScale)
	: FWorldSceneViewExtension(AutoRegister, _World)
	, ViewScale(FMath::IsFinite(_ViewScale) ? FMath::Max(_ViewScale, 1.0f) : 1.0f)
{
}

// 다른 뷰가 확장을 참조하는 동안에도 중복 확대되지 않도록 즉시 원래 배율로 돌린다.
void FBBMonsterLODDebugCamera::Deactivate()
{
	ViewScale = 1.0f;
}

// 캡처나 별도 렌더 패스를 제외하고 실제 게임 뷰포트에 그리는 로컬 플레이어 시야만 허용한다.
bool FBBMonsterLODDebugCamera::SupportsView(const FSceneView& View)
{
	if (!View.bIsGameView || View.PlayerIndex == INDEX_NONE) return false;
	if (!View.Family || !View.Family->Scene) return false;
	if (View.bIsSceneCapture || View.bIsReflectionCapture || View.bIsPlanarReflection || View.bIsVirtualTexture || View.bIsOfflineRender || View.CustomRenderPass)
		return false;
	if (View.StereoPass != EStereoscopicPass::eSSP_FULL || !View.IsPerspectiveProjection())
		return false;

	// 뷰 생성 시점에는 메인 뷰 플래그가 아직 설정되지 않아 실제 출력 대상을 확인한다.
	const UWorld* ViewWorld = View.Family->Scene->GetWorld();
	const UGameViewportClient* ViewportClient = ViewWorld ? ViewWorld->GetGameViewport() : nullptr;
	if (!IsValid(ViewportClient) || !ViewportClient->Viewport || View.Family->RenderTarget != ViewportClient->Viewport)
		return false;
	return true;
}

// 카메라와 LOD 계산이 끝난 후 렌더 뷰만 변경해 원래 시야를 화면 중앙에 유지한다.
void FBBMonsterLODDebugCamera::SetupView(FSceneViewFamily& ViewFamily, FSceneView& View)
{
	if (ViewScale <= 1.0f || !SupportsView(View)) return;

	// 비대칭 투영의 오프셋도 같은 비율로 줄이도록 클립 좌표 X와 Y를 만드는 열 전체를 조정한다.
	FMatrix Projection = View.ProjectionMatrixUnadjustedForRHI;
	for (int32 Row = 0; Row < 4; ++Row)
	{
		Projection.M[Row][0] /= ViewScale;
		Projection.M[Row][1] /= ViewScale;
	}

	// 넓어진 화면 가장자리도 렌더링하도록 파생 행렬과 컬링 프러스텀을 함께 갱신한다.
	View.UpdateProjectionMatrix(Projection);
}

// 풀에 반환되거나 파괴된 몬스터의 표식이 다음 프레임에 남지 않도록 비운다.
void FBBMonsterLODDebugCamera::ResetMarkers()
{
	InViewCount = 0;
	HiddenCount = 0;
	UnhiddenLocations.Reset();
}

// 숨김이 누락된 몬스터는 경고 대상으로 기록하고 정상적으로 숨겨진 위치에만 구를 그린다.
void FBBMonsterLODDebugCamera::RecordMonster(const ABBBasicMonsterBase& Monster, bool bOffscreen)
{
	if (!bOffscreen)
	{
		++InViewCount;
		return;
	}

	// 기본 메시 외에 블루프린트로 추가한 메시도 하나라도 표시 가능하면 경고한다.
	bool bHasVisibleMesh = false;
	const auto CheckMesh = [&bHasVisibleMesh](const UMeshComponent* Mesh)
	{
		if (Mesh->IsRegistered() && Mesh->IsVisible() && !Mesh->bHiddenInGame)
			bHasVisibleMesh = true;
	};
	Monster.ForEachComponent<UMeshComponent>(false, CheckMesh);
	if (bHasVisibleMesh)
	{
		UnhiddenLocations.Add(Monster.GetActorLocation());
		return;
	}

	// 이동하거나 시야에 복귀할 때 잔상이 남지 않도록 현재 캡슐 위치와 반경으로 한 프레임만 표시한다.
	++HiddenCount;
	DrawDebugSphere(Monster.GetWorld(), Monster.GetActorLocation(), Monster.GetSimpleCollisionRadius(), 8, FColor::Orange, false, 0.0f, SDPG_Foreground);
}

// 원래 플레이 화면의 경계와 상태별 수량, 숨김이 누락된 위치를 표시한다.
void FBBMonsterLODDebugCamera::DrawOverlay(UCanvas* Canvas, APlayerController* PlayerController) const
{
	// 디버그 캔버스는 월드 간 공유되므로 다른 PIE 창에는 그리지 않는다.
	if (!IsValid(PlayerController) || PlayerController->GetWorld() != GetWorld())
		return;
	if (!Canvas || !Canvas->SceneView || !SupportsView(*Canvas->SceneView) || ViewScale <= 1.0f)
		return;

	const FLinearColor FrameColor(0.05f, 0.9f, 1.0f);
	const FLinearColor HiddenColor = FLinearColor::FromSRGBColor(FColor::Orange);
	const FLinearColor WarningColor(1.0f, 0.05f, 0.09f);
	const FVector2D ScreenSize(Canvas->SizeX, Canvas->SizeY);
	const FVector2D PlaySize = ScreenSize / ViewScale;
	const FVector2D PlayOrigin = (ScreenSize - PlaySize) * 0.5;

	// 카메라 밖인데 표시 가능한 메시가 남은 개체는 빨간 X로 구별한다.
	for (const FVector& Location : UnhiddenLocations)
	{
		const FVector Pixel = Canvas->Project(Location);
		if (Pixel.Z <= 0.0 || Pixel.X < 0.0 || Pixel.X >= ScreenSize.X || Pixel.Y < 0.0 || Pixel.Y >= ScreenSize.Y)
			continue;
		const FVector2D Center(Pixel);
		Canvas->K2_DrawLine(Center - FVector2D(8, 8), Center + FVector2D(8, 8), 3.0f, WarningColor);
		Canvas->K2_DrawLine(Center - FVector2D(8, -8), Center + FVector2D(8, -8), 3.0f, WarningColor);
	}

	// 배율의 역수로 플레이 화면을 복원하고 수량은 관찰 범위 바깥까지 포함한다.
	Canvas->K2_DrawBox(PlayOrigin, PlaySize, 2.0f, FrameColor);
	const auto DrawLabel = [Canvas](const FString& Text, FVector2D Position, FLinearColor Color)
	{
		Canvas->K2_DrawText(UEngine::GetMediumFont(), Text, Position, FVector2D::UnitVector, Color, 0.0f, FLinearColor::Black, FVector2D::UnitVector, false, false, true);
	};
	DrawLabel(TEXT("PLAY VIEW"), PlayOrigin + FVector2D(6, 5), FrameColor);
	DrawLabel(FString::Printf(TEXT("MONSTER LOD   %.2gx   [L] Exit"), ViewScale), FVector2D(18, 16), FLinearColor::White);
	DrawLabel(FString::Printf(TEXT("In view   %d"), InViewCount), FVector2D(18, 38), FrameColor);
	DrawLabel(FString::Printf(TEXT("Hidden   %d"), HiddenCount), FVector2D(18, 60), HiddenColor);
	DrawLabel(FString::Printf(TEXT("Not hidden   %d"), UnhiddenLocations.Num()), FVector2D(18, 82), UnhiddenLocations.IsEmpty() ? FLinearColor::White : WarningColor);
}

#endif
