#include "BBMassEntity/Data/Traits/BBMassPlanarVisualizationTrait.h"

#include "BBMassEntity/Data/Tags/BBMassPlanarVisualLODTag.h"
#include "MassEntityTemplateRegistry.h"
#include "MassVisualizationLODProcessor.h"

// 높이 무시가 꺼진 설정은 기존 엔진 Trait과 등급별 수량 집계를 그대로 사용한다.
UMassMovableVisualizationTrait* UBBMassPlanarVisualizationTrait::Create(UObject& Owner, const FMassVisualizationLODParameters& Settings, bool bIgnoreHeight)
{
	// 에셋을 변경하지 않도록 런타임 설정이 표현 Trait을 소유한다.
	auto* Visual = bIgnoreHeight ? NewObject<UBBMassPlanarVisualizationTrait>(&Owner) : NewObject<UMassMovableVisualizationTrait>(&Owner);
	Visual->LODParams = Settings;

	// 거리 설정이 같아도 기본 계산기와 수평 거리 계산기가 서로의 수량 집계를 초기화하지 않게 한다.
	if (bIgnoreHeight)
		Visual->LODParams.FilterTag = FBBMassPlanarVisualLODTag::StaticStruct();
	return Visual;
}

// 전용 서버처럼 표현을 구성하지 않은 경우에는 추가 태그를 만들지 않는다.
void UBBMassPlanarVisualizationTrait::BuildTemplate(FMassEntityTemplateBuildContext& BuildContext, const UWorld& World) const
{
	Super::BuildTemplate(BuildContext, World);
	if (!BuildContext.HasTag<FMassVisualizationLODProcessorTag>())
		return;

	// 두 프로세서가 같은 등급을 중복 갱신하지 않도록 계산 태그만 바꾸고 표현 처리 태그는 유지한다.
	BuildContext.RemoveTag<FMassVisualizationLODProcessorTag>();
	BuildContext.AddTag<FBBMassPlanarVisualLODTag>();
}
