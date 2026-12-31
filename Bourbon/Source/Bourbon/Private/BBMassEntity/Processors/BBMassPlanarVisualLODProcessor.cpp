#include "BBMassEntity/Processors/BBMassPlanarVisualLODProcessor.h"

#include "BBMassEntity/Data/Tags/BBMassPlanarVisualLODTag.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Mass/EntityFragments.h"
#include "MassEntityManager.h"
#include "MassExecutionContext.h"
#include "MassLODSubsystem.h"
#include "MassRepresentationFragments.h"

namespace
{
	// 이미 소환된 엔티티도 에셋이나 태그를 변경하지 않고 두 거리 기준을 비교할 수 있다.
	TAutoConsoleVariable<bool> CVarAllowPlanarVisualLOD(TEXT("bb.Mass.AllowPlanarVisualLOD"), true, TEXT("Use XY distance for entities with Ignore Height for Visual LOD enabled. 0 = 3D, 1 = XY."));
}

// 엔진 수집기가 계산한 시야 경계 거리를 재사용하고 뷰어 위치만 갱신한다.
FBBMassPlanarLODViewers::FBBMassPlanarLODViewers() : FMassLODBaseLogic(false)
{
}

// 기본 수집기처럼 클라이언트에서는 로컬 뷰어만 거리 계산에 포함한다.
void FBBMassPlanarLODViewers::Update(TConstArrayView<FViewerInfo> ViewerInfos, bool bLocalOnly)
{
	// 한 프레임의 등급 판정과 수량 보정은 반드시 같은 거리 기준을 사용한다.
	Locations.Reset();
	if (!CVarAllowPlanarVisualLOD.GetValueOnAnyThread()) return;

	// 비활성 뷰어와 연결이 종료된 슬롯은 Mass가 무효화한 핸들로 구분한다.
	CacheViewerInformation(ViewerInfos);
	for (const FViewerLODInfo& Viewer : Viewers)
	{
		if (!Viewer.Handle.IsValid() || (bLocalOnly && !Viewer.bLocal)) continue;
		Locations.Add(Viewer.Location);
	}
}

// 시뮬레이션과 공유하는 원본은 읽기만 하고 시각 등급에 사용할 수평 거리만 별도로 구한다.
TConstArrayView<FMassViewerInfoFragment> FBBMassPlanarLODViewers::GetVisualInput(const FMassExecutionContext& Chunk)
{
	const auto Collected = Chunk.GetFragmentView<FMassViewerInfoFragment>();
	if (Locations.IsEmpty()) return Collected;

	// 청크마다 메모리를 다시 할당하지 않도록 가장 큰 청크의 용량을 유지한다.
	const auto Transforms = Chunk.GetFragmentView<FTransformFragment>();
	VisualInput.SetNum(Collected.Num(), EAllowShrinking::No);
	for (int32 Index = 0; Index < Collected.Num(); ++Index)
	{
		// 여러 뷰어 중 3D에서 가장 가까운 뷰어와 XY에서 가장 가까운 뷰어는 다를 수 있다.
		const FVector& Position = Transforms[Index].GetTransform().GetLocation();
		float ClosestDistanceSq = FLT_MAX;
		for (const FVector& Location : Locations)
			ClosestDistanceSq = FMath::Min(ClosestDistanceSq, static_cast<float>(FVector::DistSquaredXY(Position, Location)));

		VisualInput[Index].ClosestViewerDistanceSq = ClosestDistanceSq;
		VisualInput[Index].ClosestDistanceToFrustum = Collected[Index].ClosestDistanceToFrustum;
	}
	return VisualInput;
}

// 시각 표현이 필요한 월드에서 엔진의 뷰어 수집 직후 등급을 결정한다.
UBBMassPlanarVisualLODProcessor::UBBMassPlanarVisualLODProcessor()
{
	ExecutionFlags = static_cast<uint8>(EProcessorExecutionFlags::Standalone | EProcessorExecutionFlags::Client);
	ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::LOD;
	ExecutionOrder.ExecuteAfter.Add(UE::Mass::ProcessorGroupNames::LODCollector);
}

// 수평 거리 모드를 선택한 엔티티만 처리하고 거리로 제외된 청크의 갱신 주기를 보존한다.
void UBBMassPlanarVisualLODProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	FMassEntityQuery BaseQuery(EntityManager);
	BaseQuery.AddTagRequirement<FBBMassPlanarVisualLODTag>(EMassFragmentPresence::All);
	BaseQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
	BaseQuery.AddRequirement<FMassViewerInfoFragment>(EMassFragmentAccess::ReadOnly);
	BaseQuery.AddRequirement<FMassRepresentationLODFragment>(EMassFragmentAccess::ReadWrite);
	BaseQuery.AddSharedRequirement<FMassVisualizationLODSharedFragment>(EMassFragmentAccess::ReadWrite);
	ProcessorRequirements.AddSubsystemRequirement<UMassLODSubsystem>(EMassFragmentAccess::ReadOnly);

	// 표시 거리 안쪽은 매 프레임 계산하며 등급별 수량 보정도 이 쿼리에서 처리한다.
	CloseQuery = BaseQuery;
	CloseQuery.AddTagRequirement<FMassVisibilityCulledByDistanceTag>(EMassFragmentPresence::None);
	CloseQuery.RegisterWithProcessor(*this);

	// 먼 엔티티는 기본 수집기가 이번 프레임에 시야 정보를 갱신할 때만 다시 판정한다.
	FarQuery = BaseQuery;
	FarQuery.AddTagRequirement<FMassVisibilityCulledByDistanceTag>(EMassFragmentPresence::All);
	FarQuery.AddChunkRequirement<FMassVisualizationChunkFragment>(EMassFragmentAccess::ReadOnly);
	FarQuery.SetChunkFilter(&FMassVisualizationChunkFragment::ShouldUpdateVisualizationForChunk);
	FarQuery.RegisterWithProcessor(*this);
}

// 거리 입력만 교체하고 가시성, 등급 전환 완충 구간, 표현 중요도와 수량 제한은 엔진 계산기를 사용한다.
void UBBMassPlanarVisualLODProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	const UWorld* World = Context.GetWorld();
	if (!World) return;

	const auto& ViewerInfos = Context.GetSubsystemChecked<UMassLODSubsystem>().GetViewers();
	PlanarViewers.Update(ViewerInfos, World->IsNetMode(NM_Client));

	// 다른 표현 프로세서에서 사용하는 공유 계산기의 누적 수량을 건드리지 않는다.
	const UScriptStruct* PlanarTag = FBBMassPlanarVisualLODTag::StaticStruct();
	EntityManager.ForEachSharedFragment<FMassVisualizationLODSharedFragment>([PlanarTag, &ViewerInfos](FMassVisualizationLODSharedFragment& Shared)
	{
		if (Shared.FilterTag == PlanarTag)
			Shared.LODCalculator.PrepareExecution(ViewerInfos);
	});

	// 모든 대상의 등급을 먼저 결정해야 같은 설정을 공유하는 청크의 수량을 합산할 수 있다.
	const auto CalculateLOD = [this](FMassExecutionContext& Chunk)
	{
		auto& Shared = Chunk.GetMutableSharedFragment<FMassVisualizationLODSharedFragment>();
		Shared.LODCalculator.CalculateLOD(Chunk, PlanarViewers.GetVisualInput(Chunk), Chunk.GetMutableFragmentView<FMassRepresentationLODFragment>());
	};
	CloseQuery.ForEachEntityChunk(Context, CalculateLOD);
	FarQuery.ForEachEntityChunk(Context, CalculateLOD);

	// 최대 수량을 초과한 설정이 없으면 두 번째 청크 순회를 생략한다.
	bool bNeedsAdjustment = false;
	EntityManager.ForEachSharedFragment<FMassVisualizationLODSharedFragment>([PlanarTag, &bNeedsAdjustment](FMassVisualizationLODSharedFragment& Shared)
	{
		if (Shared.FilterTag != PlanarTag) return;
		Shared.bHasAdjustedDistancesFromCount = Shared.LODCalculator.AdjustDistancesFromCount();
		bNeedsAdjustment |= Shared.bHasAdjustedDistancesFromCount;
	});
	if (!bNeedsAdjustment) return;

	// 조정된 등급 경계에도 첫 판정에서 사용한 거리 기준을 동일하게 적용한다.
	CloseQuery.ForEachEntityChunk(Context, [this](FMassExecutionContext& Chunk)
	{
		auto& Shared = Chunk.GetMutableSharedFragment<FMassVisualizationLODSharedFragment>();
		if (!Shared.bHasAdjustedDistancesFromCount) return;
		Shared.LODCalculator.AdjustLODFromCount(Chunk, PlanarViewers.GetVisualInput(Chunk), Chunk.GetMutableFragmentView<FMassRepresentationLODFragment>());
	});
}
