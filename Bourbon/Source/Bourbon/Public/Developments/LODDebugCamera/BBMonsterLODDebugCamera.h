#pragma once

#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST

#include "MassEntityQuery.h"
#include "SceneViewExtension.h"

class AActor;
class UCanvas;
struct FBBMonsterLODView;
struct FMassActorFragment;
struct FMassRepresentationFragment;

// 플레이 카메라의 몬스터 LOD 판정은 유지하고 게임 화면의 관찰 범위만 넓힌다.
class FBBMonsterLODDebugCamera final : public FWorldSceneViewExtension
{
public:
	// 지정한 월드의 로컬 플레이 화면에서 사용할 관찰 배율을 저장한다.
	FBBMonsterLODDebugCamera(const FAutoRegister& AutoRegister, UWorld* _World, float _ViewScale);

	// 이전 프레임의 참조가 남아 있어도 다음 화면부터 확대를 중지한다.
	void Deactivate();

	// 현재 월드의 액터 갱신 전에 이전 OOP 집계만 비운다.
	void ResetActorMarkers();

	// OOP 몬스터의 실제 LOD 적용 결과를 기록한다.
	void RecordMonster(const AActor& Monster, bool bOffscreen);

	// 월드의 소환 처리가 끝나면 Mass가 계산한 두 LOD와 실제 표현 상태를 읽는다.
	void RecordMassMonsters(const FBBMonsterLODView& PlayView, float DeltaSeconds);

	// 플레이 화면 경계와 상태별 수량, 메시 숨김 누락 경고를 그린다.
	void DrawOverlay(UCanvas* Canvas, APlayerController* PlayerController) const;

	// 플레이 카메라의 위치와 방향을 그대로 두고 최종 렌더 뷰의 투영 범위를 넓힌다.
	virtual void SetupView(FSceneViewFamily& ViewFamily, FSceneView& View) override;

private:
	// 로컬 플레이어의 게임 화면에만 관찰용 투영과 경계를 적용할 수 있는지 확인한다.
	static bool SupportsView(const FSceneView& View);

	// 표현 등급과 별개로 현재 적용된 표현, 액터 준비 상태와 누락 여부를 기록한다.
	void RecordRepresentation(const FVector& Location, const FMassRepresentationFragment& Representation, const FMassActorFragment* ActorInfo, bool bWaitingForLOD);

	// 아직 등급이 없거나 해당 LOD를 사용하지 않는 개체는 별도로 집계한다.
	struct FBBLODCounts
	{
		int32 High = 0;
		int32 Medium = 0;
		int32 Low = 0;
		int32 Off = 0;
		int32 Unset = 0;
	};

	struct FBBMassCounts
	{
		int32 Total = 0;
		FBBLODCounts Simulation;
		FBBLODCounts Visualization;
		int32 InView = 0;
		int32 OutsideFrustum = 0;
		int32 BeyondDistance = 0;
		int32 HighActors = 0;
		int32 LowActors = 0;
		int32 SkinnedInstances = 0;
		int32 StaticInstances = 0;
		int32 None = 0;
		int32 ActiveActors = 0;
	};

	float ViewScale;
	int32 ActorInViewCount = 0;
	int32 ActorHiddenCount = 0;
	TArray<FVector> ActorWarnings;

	// 쿼리만 재사용하고 엔티티 핸들과 프래그먼트 참조는 프레임 사이에 보관하지 않는다.
	TOptional<FMassEntityQuery> MonsterQuery;
	FBBMassCounts MassCounts;
	TArray<FVector> EntityOnlyPoints;
	TArray<FVector> NonePoints;
	TArray<FVector> PendingPoints;
	TArray<FVector> MissingActorPoints;
};

#endif
