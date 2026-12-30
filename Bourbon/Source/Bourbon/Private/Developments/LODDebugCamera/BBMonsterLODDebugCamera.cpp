#include "Developments/LODDebugCamera/BBMonsterLODDebugCamera.h"

#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST

#include "Developments/LODDebugCamera/BBMonsterLODView.h"
#include "BBMassEntity/Data/Fragments/BBMassMonsterFragment.h"
#include "Components/MeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Mass/EntityFragments.h"
#include "MassActorSubsystem.h"
#include "MassEntityManager.h"
#include "MassEntityUtils.h"
#include "MassExecutionContext.h"
#include "MassRepresentationFragments.h"
#include "MassSimulationLOD.h"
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

// 월드의 소환 처리가 끝나면 Mass가 계산한 두 LOD와 실제 표현 상태를 읽는다.
void FBBMonsterLODDebugCamera::RecordMassMonsters(const FBBMonsterLODView& PlayView, float DeltaSeconds)
{
	// 관찰용 카메라의 투영과 무관하게 Mass가 마지막으로 결정한 값만 표시한다.
	MassCounts = {};
	EntityOnlyPoints.Reset();
	NonePoints.Reset();
	PendingPoints.Reset();
	MissingActorPoints.Reset();
	if (!PlayView.HasViews()) return;

	// 표현이나 LOD를 생략한 엔티티도 포함하고, 관찰 중에는 데이터를 변경하지 않는다.
	FMassEntityManager* Manager = UE::Mass::Utils::GetEntityManager(GetWorld());
	if (!Manager || Manager->IsProcessing()) return;
	if (!MonsterQuery || MonsterQuery->GetEntityManager().Get() != Manager)
	{
		MonsterQuery.Emplace(Manager->AsShared());
		MonsterQuery->AddRequirement<FBBMassMonsterFragment>(EMassFragmentAccess::ReadOnly);
		MonsterQuery->AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
		MonsterQuery->AddRequirement<FMassSimulationLODFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional);
		MonsterQuery->AddRequirement<FMassRepresentationLODFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional);
		MonsterQuery->AddRequirement<FMassRepresentationFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional);
		MonsterQuery->AddRequirement<FMassActorFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional);
	}

	// 관찰 때문에 다른 시스템의 지연 명령이 실행되지 않도록 자동 처리를 끈다.
	FMassExecutionContext Context(*Manager, DeltaSeconds, false);
	const auto ReadChunk = [this](FMassExecutionContext& Chunk)
	{
		const auto Monsters = Chunk.GetFragmentView<FBBMassMonsterFragment>();
		const auto Transforms = Chunk.GetFragmentView<FTransformFragment>();
		const auto Simulation = Chunk.GetFragmentView<FMassSimulationLODFragment>();
		const auto Visualization = Chunk.GetFragmentView<FMassRepresentationLODFragment>();
		const auto Representations = Chunk.GetFragmentView<FMassRepresentationFragment>();
		const auto Actors = Chunk.GetFragmentView<FMassActorFragment>();

		// 시뮬레이션과 표현 등급은 서로 독립적이며 첫 판정 전에는 Max일 수 있다.
		const auto CountLOD = [](FBBLODCounts& Counts, EMassLOD::Type LOD)
		{
			switch (LOD)
			{
			case EMassLOD::High: ++Counts.High; break;
			case EMassLOD::Medium: ++Counts.Medium; break;
			case EMassLOD::Low: ++Counts.Low; break;
			case EMassLOD::Off: ++Counts.Off; break;
			default: ++Counts.Unset; break;
			}
		};

		for (int32 Index = 0; Index < Monsters.Num(); ++Index)
		{
			// 소환 초기화 전이거나 이미 회수를 요청한 엔티티는 집계하지 않는다.
			if (Monsters[Index].StatsId <= 0 || Monsters[Index].bPendingDespawn)
				continue;

			++MassCounts.Total;
			const EMassLOD::Type SimulationLOD = Simulation.IsEmpty() ? EMassLOD::Max : Simulation[Index].LOD.GetValue();
			const EMassLOD::Type VisualLOD = Visualization.IsEmpty() ? EMassLOD::Max : Visualization[Index].LOD.GetValue();
			CountLOD(MassCounts.Simulation, SimulationLOD);
			CountLOD(MassCounts.Visualization, VisualLOD);

			// 화면 밖 판정과 표현 등급 Off는 독립적으로 전환될 수 있다.
			if (!Visualization.IsEmpty())
			{
				switch (Visualization[Index].Visibility)
				{
				case EMassVisibility::CanBeSeen: ++MassCounts.InView; break;
				case EMassVisibility::CulledByFrustum: ++MassCounts.OutsideFrustum; break;
				case EMassVisibility::CulledByDistance: ++MassCounts.BeyondDistance; break;
				default: break;
				}
			}

			const FVector Location = Transforms[Index].GetTransform().GetLocation();
			if (Representations.IsEmpty())
			{
				EntityOnlyPoints.Add(Location);
				continue;
			}
			const FMassActorFragment* ActorInfo = Actors.IsEmpty() ? nullptr : &Actors[Index];
			RecordRepresentation(Location, Representations[Index], ActorInfo, VisualLOD == EMassLOD::Max);
		}
	};
	MonsterQuery->ForEachEntityChunk(Context, ReadChunk);
}

// 표현이 바뀌는 동안에도 실제 표현 종류와 다음 액터의 준비 상태를 구분한다.
void FBBMonsterLODDebugCamera::RecordRepresentation(const FVector& Location, const FMassRepresentationFragment& Representation, const FMassActorFragment* ActorInfo, bool bWaitingForLOD)
{
	const bool bPending = bWaitingForLOD || Representation.ActorSpawnRequestHandle.IsValid() || Representation.IsWaitingForActorVisualReadiness();
	if (bPending)
		PendingPoints.Add(Location);

	// 인스턴스와 None은 액터 없이도 정상이며, 남아 있는 비활성 액터는 세지 않는다.
	switch (Representation.CurrentRepresentation)
	{
	case EMassRepresentationType::HighResSpawnedActor:
		++MassCounts.HighActors;
		break;
	case EMassRepresentationType::LowResSpawnedActor:
		++MassCounts.LowActors;
		break;
	case EMassRepresentationType::SkinnedMeshInstance:
		++MassCounts.SkinnedInstances;
		return;
	case EMassRepresentationType::StaticMeshInstance:
		++MassCounts.StaticInstances;
		return;
	case EMassRepresentationType::None:
		++MassCounts.None;
		if (!bPending)
			NonePoints.Add(Location);
		return;
	}

	// 액터 표현이 확정된 경우에만 같은 월드의 살아 있는 연결을 검사한다.
	if (Representation.IsWaitingForActorVisualReadiness()) return;
	const AActor* Body = ActorInfo ? ActorInfo->Get() : nullptr;
	if (IsValid(Body) && !Body->IsActorBeingDestroyed() && Body->GetWorld() == GetWorld())
		++MassCounts.ActiveActors;
	else if (!bPending)
		MissingActorPoints.Add(Location);
}

// 원래 플레이 화면의 경계와 두 LOD, 실제 표현 수량과 대기 상태를 표시한다.
void FBBMonsterLODDebugCamera::DrawOverlay(UCanvas* Canvas, APlayerController* PlayerController) const
{
	// 디버그 캔버스는 월드 간 공유되므로 다른 PIE 창에는 그리지 않는다.
	if (!IsValid(PlayerController) || PlayerController->GetWorld() != GetWorld())
		return;
	if (!Canvas || !Canvas->SceneView || !SupportsView(*Canvas->SceneView) || ViewScale <= 1.0f)
		return;

	const FLinearColor FrameColor(0.05f, 0.9f, 1.0f);
	const FLinearColor EntityColor(0.2f, 1.0f, 0.35f);
	const FLinearColor NoneColor = FLinearColor::FromSRGBColor(FColor::Orange);
	const FLinearColor PendingColor(0.65f, 0.45f, 1.0f);
	const FLinearColor WarningColor(1.0f, 0.05f, 0.09f);
	const FVector2D ScreenSize(Canvas->SizeX, Canvas->SizeY);
	const FVector2D PlaySize = ScreenSize / ViewScale;
	const FVector2D PlayOrigin = (ScreenSize - PlaySize) * 0.5;

	// 정상적인 표현 생략과 생성 대기는 색이 다른 +로, 실제 누락은 빨간 X로 구분한다.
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
	DrawMarkers(EntityOnlyPoints, EntityColor, false);
	DrawMarkers(NonePoints, NoneColor, false);
	DrawMarkers(PendingPoints, PendingColor, false);
	DrawMarkers(ActorWarnings, WarningColor, true);
	DrawMarkers(MissingActorPoints, WarningColor, true);

	// 배율의 역수로 플레이 화면을 복원하고 수량은 관찰 범위 바깥까지 포함한다.
	Canvas->K2_DrawBox(PlayOrigin, PlaySize, 2.0f, FrameColor);
	const auto DrawLabel = [Canvas](const FString& Text, FVector2D Position, FLinearColor Color)
	{
		Canvas->K2_DrawText(UEngine::GetMediumFont(), Text, Position, FVector2D::UnitVector, Color, 0.0f, FLinearColor::Black, FVector2D::UnitVector, false, false, true);
	};
	DrawLabel(TEXT("PLAY VIEW"), PlayOrigin + FVector2D(6, 5), FrameColor);
	DrawLabel(FString::Printf(TEXT("MONSTER LOD   %.2gx   [L] Exit"), ViewScale), FVector2D(18, 16), FLinearColor::White);
	DrawLabel(FString::Printf(TEXT("OOP      In view %d    Hidden %d    Not hidden %d"), ActorInViewCount, ActorHiddenCount, ActorWarnings.Num()), FVector2D(18, 40), ActorWarnings.IsEmpty() ? FrameColor : WarningColor);
	DrawLabel(FString::Printf(TEXT("MASS   Entities %d    Active actors %d"), MassCounts.Total, MassCounts.ActiveActors), FVector2D(18, 64), FLinearColor::White);
	const auto DrawLOD = [&DrawLabel](const TCHAR* Label, const FBBLODCounts& Counts, float Y)
	{
		DrawLabel(FString::Printf(TEXT("%s   High %d    Medium %d    Low %d    Off %d    Unset %d"), Label, Counts.High, Counts.Medium, Counts.Low, Counts.Off, Counts.Unset), FVector2D(18, Y), FLinearColor::White);
	};
	DrawLOD(TEXT("Simulation"), MassCounts.Simulation, 86);
	DrawLOD(TEXT("Visual LOD"), MassCounts.Visualization, 108);
	DrawLabel(FString::Printf(TEXT("In view %d    Outside frustum %d    Beyond distance %d"), MassCounts.InView, MassCounts.OutsideFrustum, MassCounts.BeyondDistance), FVector2D(18, 130), FLinearColor::White);
	DrawLabel(FString::Printf(TEXT("Actors High %d / Low %d    Skinned %d    Static %d    None %d"), MassCounts.HighActors, MassCounts.LowActors, MassCounts.SkinnedInstances, MassCounts.StaticInstances, MassCounts.None), FVector2D(18, 152), FLinearColor::White);

	// 대기 표식은 현재 표현 종류와 겹칠 수 있으므로 독립된 범례로 표시한다.
	DrawLabel(FString::Printf(TEXT("+ Entity only %d"), EntityOnlyPoints.Num()), FVector2D(18, 174), EntityColor);
	DrawLabel(FString::Printf(TEXT("+ Idle None %d"), NonePoints.Num()), FVector2D(180, 174), NoneColor);
	DrawLabel(FString::Printf(TEXT("+ Pending %d"), PendingPoints.Num()), FVector2D(334, 174), PendingColor);
	if (!MissingActorPoints.IsEmpty())
		DrawLabel(FString::Printf(TEXT("X Missing actor %d"), MissingActorPoints.Num()), FVector2D(18, 196), WarningColor);
}

#endif
