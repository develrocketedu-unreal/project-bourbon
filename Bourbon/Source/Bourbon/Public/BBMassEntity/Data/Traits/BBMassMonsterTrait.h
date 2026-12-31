// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "MassEntityTraitBase.h"
#include "MassRepresentationFragments.h"
#include "MassSimulationLOD.h"
#include "BBMassMonsterTrait.generated.h"

class UMassEntityConfigAsset;

// 종류별 게임플레이 데이터와 내장 Mass LOD에 전달할 에디터 설정을 정의한다.
UCLASS()
class BOURBON_API UBBMassMonsterTrait : public UMassEntityTraitBase
{
	GENERATED_BODY()

public:
	// 근거리부터 원거리까지 등급별 기본 시뮬레이션 주기를 지정한다.
	UBBMassMonsterTrait();

	// 일반 몬스터에게 필요한 Fragment를 등록한다.
	virtual void BuildTemplate(FMassEntityTemplateBuildContext& BuildContext, const UWorld& World) const override;

	// 원본 에셋을 유지하면서 월드에서 재사용할 내장 이동, 회피, LOD 및 표현 설정을 구성한다.
	UMassEntityConfigAsset* CreateRuntimeConfig(UObject& Owner, UMassEntityConfigAsset& Source, UClass* HighClass, float MaxMonsterSpeed) const;

	// 정지 거리에 이만큼 가까워지면 멈추고, 두 배 이상 멀어지면 다시 추적한다.
	UPROPERTY(EditAnywhere, Category = "Monster|Movement", meta = (ClampMin = "0.0", Units = "cm"))
	float ArrivalTolerance = 10.0f;

	// 단순 추적 중 플레이어와의 수평 거리가 이 값 이상이면 전방에 재배치한다. 0이면 비활성화한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Movement", meta = (ClampMin = "0.0", Units = "cm"))
	float RelocationDistance = 3000.0f;

	// 기존 레벨은 이 항목이 비어 있으면 매니저의 Body Class를 사용한다.
	UPROPERTY(EditAnywhere, Category = "Monster|Representation", meta = (MetaClass = "/Script/Bourbon.BBMassMonsterBody"))
	TSoftClassPtr<AActor> HighResTemplateActor;

	// 저비용 액터가 없으면 같은 고품질 액터를 유지한다.
	UPROPERTY(EditAnywhere, Category = "Monster|Representation", meta = (MetaClass = "/Script/Bourbon.BBMassMonsterBody"))
	TSoftClassPtr<AActor> LowResTemplateActor;

	// Low 등급에서 사용할 메시와 애니메이션 공급자 및 캡슐 중심 기준 상대 변환이다.
	UPROPERTY(EditAnywhere, Category = "Monster|Representation")
	FSkinnedMeshInstanceVisualizationDesc LowMesh;

	UPROPERTY(EditAnywhere, Category = "Monster|Representation")
	FAnimSequenceTrackAutoPlayData LowAnimation;

	UPROPERTY(EditAnywhere, Category = "Monster|LOD")
	FMassVisualizationLODParameters VisualizationLOD;

	// 시각 등급에만 카메라와의 수평 거리를 사용한다. 시야 판정과 시뮬레이션은 3D로 유지한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|LOD", meta = (DisplayName = "Ignore Height for Visual LOD"))
	bool bIgnoreHeightForVisualLOD = false;

	UPROPERTY(EditAnywhere, Category = "Monster|LOD")
	FMassSimulationLODParameters SimulationLOD;

	UPROPERTY(EditAnywhere, Category = "Monster|LOD")
	FMassSimulationVariableTickParameters VariableTick;
};
