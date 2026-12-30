#include "Character/Monster/BBMonsterLODDebugCamera.h"

#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST

#include "Character/Monster/BBMonsterLODView.h"
#include "Character/Monster/Mass/BBMassMonsterFragment.h"
#include "Character/Monster/Mass/BBMassMonsterMoveFragment.h"
#include "Components/MeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkinnedMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Mass/EntityFragments.h"
#include "MassEntityManager.h"
#include "MassEntityUtils.h"
#include "MassExecutionContext.h"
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
	// 렌더 뷰가 확장을 계속 참조하더라도 월드의 엔티티 매니저는 여기서 놓는다.
	MonsterQuery.Reset();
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

// 현재 월드의 액터 갱신 전에 이전 OOP 집계만 비운다.
void FBBMonsterLODDebugCamera::ResetActorMarkers()
{
	ActorInViewCount = 0;
	ActorHiddenCount = 0;
	ActorWarnings.Reset();
}

// OOP 몬스터의 실제 LOD 적용 결과를 기록한다.
void FBBMonsterLODDebugCamera::RecordMonster(const AActor& Monster, bool bOffscreen)
{
	if (!bOffscreen)
	{
		++ActorInViewCount;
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
	if (bHasVisibleMesh && !Monster.IsHidden())
	{
		ActorWarnings.Add(Monster.GetActorLocation());
		return;
	}

	// 이동하거나 시야에 복귀할 때 잔상이 남지 않도록 현재 캡슐 위치와 반경으로 한 프레임만 표시한다.
	++ActorHiddenCount;
	DrawDebugSphere(Monster.GetWorld(), Monster.GetActorLocation(), Monster.GetSimpleCollisionRadius(), 8, FColor::Orange, false, 0.0f, SDPG_Foreground);
}

// 월드의 소환 처리가 끝나면 살아 있는 Mass 몬스터의 현재 위치와 표시 상태를 읽는다.
void FBBMonsterLODDebugCamera::RecordMassMonsters(const FBBMonsterLODView& PlayView, float DeltaSeconds)
{
	// 마지막 개체가 회수되거나 시야가 준비되지 않은 프레임에도 잔상을 남기지 않는다.
	MassInViewCount = 0;
	MassOutsideCount = 0;
	MassHiddenCount = 0;
	MassWarnings.Reset();
	MassPointsInView.Reset();
	MassPointsOutside.Reset();
	if (!PlayView.HasViews()) return;

	// 매니저나 소환 방식에 관계없이 같은 월드의 몬스터만 읽기 전용으로 순회한다.
	FMassEntityManager* Manager = UE::Mass::Utils::GetEntityManager(GetWorld());
	if (!Manager || Manager->IsProcessing()) return;
	if (!MonsterQuery || MonsterQuery->GetEntityManager().Get() != Manager)
	{
		MonsterQuery.Emplace(Manager->AsShared());
		MonsterQuery->AddRequirement<FBBMassMonsterFragment>(EMassFragmentAccess::ReadOnly);
		MonsterQuery->AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
		MonsterQuery->AddRequirement<FBBMassMonsterMoveFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional);
	}

	// 관찰 때문에 다른 시스템의 지연 명령이 실행되지 않도록 자동 처리를 끈다.
	FMassExecutionContext Context(*Manager, DeltaSeconds, false);
	const auto ReadChunk = [this, &PlayView](FMassExecutionContext& Chunk)
	{
		const auto Monsters = Chunk.GetFragmentView<FBBMassMonsterFragment>();
		const auto Transforms = Chunk.GetFragmentView<FTransformFragment>();
		const auto Moves = Chunk.GetFragmentView<FBBMassMonsterMoveFragment>();
		for (int32 Index = 0; Index < Monsters.Num(); ++Index)
		{
			// 소환 초기화 전이거나 이미 회수를 요청한 엔티티는 집계하지 않는다.
			if (Monsters[Index].StatsId <= 0 || Monsters[Index].bPendingDespawn)
				continue;
			const AActor* Body = Moves.IsEmpty() ? nullptr : Moves[Index].Body.Get();
			RecordMassMonster(PlayView, Transforms[Index].GetTransform().GetLocation(), Body);
		}
	};
	MonsterQuery->ForEachEntityChunk(Context, ReadChunk);
}

// 표현 메시가 없으면 위치만 표시하고, 있으면 시야 밖에서 숨겨졌는지 검사한다.
void FBBMonsterLODDebugCamera::RecordMassMonster(const FBBMonsterLODView& PlayView, const FVector& Location, const AActor* Body)
{
	// 연결된 액터가 없을 때도 소환 위치 자체를 기준으로 화면 경계를 확인할 수 있다.
	FBox Bounds(Location, Location);
	bool bHasMesh = false;
	bool bHasVisibleMesh = false;
	if (IsValid(Body) && !Body->IsActorBeingDestroyed() && Body->GetWorld() == GetWorld())
	{
		// 숨겨진 메시까지 포함해 캡슐이나 메시 일부만 원래 플레이 화면에 걸쳐도 안쪽으로 판정한다.
		const USceneComponent* Root = Body->GetRootComponent();
		if (Root && Root->IsRegistered())
			Bounds = Root->Bounds.GetBox();
		const auto CheckMesh = [&Bounds, &bHasMesh, &bHasVisibleMesh](const UMeshComponent* Mesh)
		{
			if (!Mesh->IsRegistered()) return;
			// 컴포넌트만 있고 실제 메시 에셋이 비어 있으면 계속 위치 표식을 사용한다.
			if (const auto* SkinnedMesh = Cast<USkinnedMeshComponent>(Mesh); SkinnedMesh && !SkinnedMesh->GetSkinnedAsset())
				return;
			if (const auto* StaticMesh = Cast<UStaticMeshComponent>(Mesh); StaticMesh && !StaticMesh->GetStaticMesh())
				return;
			Bounds += Mesh->Bounds.GetBox();
			bHasMesh = true;
			bHasVisibleMesh |= Mesh->IsVisible() && !Mesh->bHiddenInGame;
		};
		Body->ForEachComponent<UMeshComponent>(false, CheckMesh);
	}

	if (!PlayView.IsOffscreen(Bounds))
	{
		++MassInViewCount;
		if (!bHasMesh)
			MassPointsInView.Add(Location);
		return;
	}

	// 메시가 없는 엔티티는 LOD로 숨긴 개체나 숨김 누락 경고에 포함하지 않는다.
	++MassOutsideCount;
	if (!bHasMesh)
	{
		MassPointsOutside.Add(Location);
		return;
	}
	if (bHasVisibleMesh && !Body->IsHidden())
	{
		MassWarnings.Add(Body->GetActorLocation());
		return;
	}

	++MassHiddenCount;
	DrawDebugSphere(GetWorld(), Body->GetActorLocation(), Body->GetSimpleCollisionRadius(), 8, FColor::Orange, false, 0.0f, SDPG_Foreground);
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
	const FLinearColor PointColor(0.2f, 1.0f, 0.35f);
	const FLinearColor HiddenColor = FLinearColor::FromSRGBColor(FColor::Orange);
	const FLinearColor WarningColor(1.0f, 0.05f, 0.09f);
	const FVector2D ScreenSize(Canvas->SizeX, Canvas->SizeY);
	const FVector2D PlaySize = ScreenSize / ViewScale;
	const FVector2D PlayOrigin = (ScreenSize - PlaySize) * 0.5;

	// 메시 없는 엔티티는 화면 크기가 일정한 +로, 시야 밖에 표시된 메시는 빨간 X로 그린다.
	const auto DrawMarkers = [Canvas, ScreenSize](TConstArrayView<FVector> Locations, FLinearColor Color, bool bWarning)
	{
		const FVector2D First = bWarning ? FVector2D(8, 8) : FVector2D(5, 0);
		const FVector2D Second = bWarning ? FVector2D(8, -8) : FVector2D(0, 5);
		for (const FVector& Location : Locations)
		{
			const FVector Pixel = Canvas->Project(Location);
			if (Pixel.Z <= 0.0 || Pixel.X < 0.0 || Pixel.X >= ScreenSize.X || Pixel.Y < 0.0 || Pixel.Y >= ScreenSize.Y)
				continue;
			const FVector2D Center(Pixel);
			Canvas->K2_DrawLine(Center - First, Center + First, 2.5f, Color);
			Canvas->K2_DrawLine(Center - Second, Center + Second, 2.5f, Color);
		}
	};
	DrawMarkers(MassPointsInView, PointColor, false);
	DrawMarkers(MassPointsOutside, HiddenColor, false);
	DrawMarkers(ActorWarnings, WarningColor, true);
	DrawMarkers(MassWarnings, WarningColor, true);

	// 배율의 역수로 플레이 화면을 복원하고 수량은 관찰 범위 바깥까지 포함한다.
	Canvas->K2_DrawBox(PlayOrigin, PlaySize, 2.0f, FrameColor);
	const auto DrawLabel = [Canvas](const FString& Text, FVector2D Position, FLinearColor Color)
	{
		Canvas->K2_DrawText(UEngine::GetMediumFont(), Text, Position, FVector2D::UnitVector, Color, 0.0f, FLinearColor::Black, FVector2D::UnitVector, false, false, true);
	};
	DrawLabel(TEXT("PLAY VIEW"), PlayOrigin + FVector2D(6, 5), FrameColor);
	DrawLabel(FString::Printf(TEXT("MONSTER LOD   %.2gx   [L] Exit"), ViewScale), FVector2D(18, 16), FLinearColor::White);
	DrawLabel(FString::Printf(TEXT("OOP      In view %d    Hidden %d    Not hidden %d"), ActorInViewCount, ActorHiddenCount, ActorWarnings.Num()), FVector2D(18, 40), ActorWarnings.IsEmpty() ? FrameColor : WarningColor);
	DrawLabel(FString::Printf(TEXT("MASS   Total %d    In view %d    Outside %d"), MassInViewCount + MassOutsideCount, MassInViewCount, MassOutsideCount), FVector2D(18, 64), FLinearColor::White);
	DrawLabel(FString::Printf(TEXT("  +  No mesh in view   %d"), MassPointsInView.Num()), FVector2D(18, 86), PointColor);
	DrawLabel(FString::Printf(TEXT("  +  No mesh outside   %d"), MassPointsOutside.Num()), FVector2D(18, 108), HiddenColor);
	DrawLabel(FString::Printf(TEXT("      Hidden %d    Not hidden %d"), MassHiddenCount, MassWarnings.Num()), FVector2D(18, 130), MassWarnings.IsEmpty() ? FLinearColor::White : WarningColor);
}

#endif
