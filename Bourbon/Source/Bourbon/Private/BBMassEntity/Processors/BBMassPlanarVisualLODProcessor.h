#pragma once

#include "CoreMinimal.h"
#include "MassEntityQuery.h"
#include "MassLODFragments.h"
#include "MassLODLogic.h"
#include "MassProcessor.h"
#include "BBMassPlanarVisualLODProcessor.generated.h"

// Mass의 뷰어 선택 규칙은 유지하고 시각 등급 계산에 전달할 거리만 따로 준비한다.
struct FBBMassPlanarLODViewers final : private FMassLODBaseLogic
{
	// 시야 정보는 기본 수집기에서 받으므로 뷰어의 프러스텀 생성을 생략한다.
	FBBMassPlanarLODViewers();

	// 현재 월드에서 거리 계산에 참여하는 뷰어 위치를 한 번만 모은다.
	void Update(TConstArrayView<FViewerInfo> ViewerInfos, bool bLocalOnly);

	// 청크를 처리하는 동안만 유효한 시각 등급 계산용 입력을 반환한다.
	TConstArrayView<FMassViewerInfoFragment> GetVisualInput(const FMassExecutionContext& Chunk);

private:
	TArray<FVector, TInlineAllocator<2>> Locations;
	TArray<FMassViewerInfoFragment> VisualInput;
};

// 전용 태그를 가진 엔티티의 시각 등급을 계산하고 실제 표현 교체는 Mass에 맡긴다.
UCLASS()
class UBBMassPlanarVisualLODProcessor final : public UMassProcessor
{
	GENERATED_BODY()

public:
	// 기본 거리 수집이 끝난 뒤 표현 선택 전에 실행한다.
	UBBMassPlanarVisualLODProcessor();

protected:
	// 거리로 제외된 청크에만 엔진의 가변 갱신 주기를 적용한다.
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;

	// 수평 거리로 시각 등급을 계산하고 등급별 최대 수량을 적용한다.
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
	FMassEntityQuery CloseQuery;
	FMassEntityQuery FarQuery;
	FBBMassPlanarLODViewers PlanarViewers;
};
