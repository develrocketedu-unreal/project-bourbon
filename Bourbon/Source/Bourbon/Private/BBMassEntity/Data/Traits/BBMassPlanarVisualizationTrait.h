#pragma once

#include "CoreMinimal.h"
#include "MassMovableVisualizationTrait.h"
#include "BBMassPlanarVisualizationTrait.generated.h"

// 이동형 표현의 생성과 전환은 엔진에 맡기고 시각 등급을 계산할 프로세서만 선택한다.
UCLASS(Hidden)
class UBBMassPlanarVisualizationTrait final : public UMassMovableVisualizationTrait
{
	GENERATED_BODY()

public:
	// 높이 무시 여부에 따라 원본 설정을 복사할 런타임 표현 Trait을 생성한다.
	static UMassMovableVisualizationTrait* Create(UObject& Owner, const FMassVisualizationLODParameters& Settings, bool bIgnoreHeight);

	// 기본 표현 구성이 끝난 템플릿에서 시각 등급 계산 태그만 교체한다.
	virtual void BuildTemplate(FMassEntityTemplateBuildContext& BuildContext, const UWorld& World) const override;
};
