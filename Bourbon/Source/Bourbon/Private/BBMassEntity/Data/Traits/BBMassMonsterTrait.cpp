#include "BBMassEntity/Data/Traits/BBMassMonsterTrait.h"

#include "BBMassEntity/Representation/BBMassMonsterBody.h"
#include "BBMassEntity/Data/Traits/BBMassMonsterMovementTrait.h"
#include "BBMassEntity/Data/Traits/BBMassMonsterSimulationTrait.h"
#include "BBMassEntity/Data/Traits/BBMassMonsterSteeringTrait.h"
#include "BBMassEntity/Data/Traits/BBMassPlanarVisualizationTrait.h"
#include "BBMassEntity/Data/Fragments/BBMassMonsterCollisionFragment.h"
#include "BBMassEntity/Data/Fragments/BBMassMonsterFragment.h"
#include "BBMassEntity/Data/Fragments/BBMassMonsterMoveFragment.h"
#include "BBMassEntity/Data/Tags/BBMassMonsterStateTags.h"
#include "Animation/AnimSequenceTransformProviderData.h"
#include "Avoidance/MassAvoidanceTrait.h"
#include "Avoidance/MassNavigationObstacleTrait.h"
#include "Engine/SkinnedAsset.h"
#include "Example/MassSimpleMovementTrait.h"
#include "Mass/EntityFragments.h"
#include "MassActorSubsystem.h"
#include "MassCommonFragments.h"
#include "MassEntityConfigAsset.h"
#include "MassEntityTemplateRegistry.h"
#include "MassSpringMovementTrait.h"
#include "SmoothOrientation/MassSmoothOrientationTrait.h"
#include "Utilities/KzLog.h"

namespace
{
	// 거리 구간이 겹치거나 역전되면 등급 계산 시 잘못된 보간 비율이 만들어진다.
	bool AreLODRangesValid(const float (&Distances)[EMassLOD::Max], const int32 (&Counts)[EMassLOD::Max])
	{
		if (Distances[0] != 0.0f) return false;
		for (int32 Index = 0; Index < EMassLOD::Max; ++Index)
		{
			if (!FMath::IsFinite(Distances[Index]) || Counts[Index] < 0)
				return false;
			if (Index > 0 && Distances[Index] <= Distances[Index - 1])
				return false;
		}
		return true;
	}

	// 가시성, 시뮬레이션의 독립적인 등급 설정을 템플릿 생성 전에 검사한다.
	bool IsLODValid(const UBBMassMonsterTrait& Trait)
	{
		const auto& View = Trait.VisualizationLOD;
		const auto& Simulation = Trait.SimulationLOD;
		if (!AreLODRangesValid(Simulation.LODDistance, Simulation.LODMaxCount)) return false;
		if (!AreLODRangesValid(View.BaseLODDistance, View.LODMaxCount)) return false;
		if (!AreLODRangesValid(View.VisibleLODDistance, View.LODMaxCount)) return false;
		// 기본 프로세서는 별도 필터 태그가 없는 설정만 처리한다.
		if (View.FilterTag) return false;
		for (float Value : {View.BufferHysteresisOnDistancePercentage, Simulation.BufferHysteresisOnDistancePercentage, View.DistanceToFrustum, View.DistanceToFrustumHysteresis})
		{
			if (!FMath::IsFinite(Value) || Value < 0.0f) return false;
		}
		for (float Interval : Trait.VariableTick.TickRates)
		{
			if (!FMath::IsFinite(Interval) || Interval < 0.0f) return false;
		}
		return true;
	}

	// 애니메이션과 메시가 Low 구간을 모두 처리할 수 있어야 액터를 인스턴스로 교체한다.
	bool CanUseLowMesh(const FSkinnedMeshInstanceVisualizationDesc& Desc, const FAnimSequenceTrackAutoPlayData& Animation)
	{
		if (!Desc.IsValid() || Animation.SequenceIndex < 0) return false;
		if (!FMath::IsFinite(Animation.PlayRate) || !FMath::IsFinite(Animation.Position) || !FMath::IsFinite(Animation.BlendTime) || Animation.BlendTime < 0.0f)
			return false;
		if (Desc.bUseTransformOffset && !Desc.TransformOffset.IsValid()) return false;
		for (const auto& Mesh : Desc.Meshes)
		{
			if (!Mesh.Asset || !Mesh.InstancedSkinnedMeshComponentClass || !Mesh.LocalTransform.IsValid())
				return false;
			if (!FMath::IsFinite(Mesh.MinLODSignificance) || !FMath::IsFinite(Mesh.MaxLODSignificance))
				return false;
			if (Mesh.MinLODSignificance > static_cast<float>(EMassLOD::Low) || Mesh.MaxLODSignificance < static_cast<float>(EMassLOD::Off))
				return false;
			const auto* Provider = Cast<UAnimSequenceTransformProviderData>(Mesh.TransformProvider);
			if (!Provider || !Provider->GetSequences().IsValidIndex(Animation.SequenceIndex))
				return false;
			const UAnimSequence* Sequence = Provider->GetSequences()[Animation.SequenceIndex].Sequence;
			if (!IsValid(Sequence) || Sequence->GetSkeleton() != Mesh.Asset->GetSkeleton())
				return false;
		}
		return true;
	}
}

// 근거리부터 원거리까지 등급별 기본 시뮬레이션 주기를 지정한다.
UBBMassMonsterTrait::UBBMassMonsterTrait()
{
	VariableTick.TickRates[EMassLOD::High] = 0.0f;
	VariableTick.TickRates[EMassLOD::Medium] = 1.0f / 30.0f;
	VariableTick.TickRates[EMassLOD::Low] = 0.1f;
	VariableTick.TickRates[EMassLOD::Off] = 0.2f;
}

// 표현이 교체되어도 유지할 전투, 이동, 충돌 정보와 엔진의 액터 매핑을 등록한다.
void UBBMassMonsterTrait::BuildTemplate(FMassEntityTemplateBuildContext& BuildContext, const UWorld& World) const
{
	BuildContext.AddFragment<FTransformFragment>();
	BuildContext.AddFragment<FBBMassMonsterFragment>();
	// 소환 직후부터 단순 추적을 시작하고 이동 프로세서가 정지 시점에 행동 태그를 교체한다.
	BuildContext.AddTag<FBBMassMonsterChaseTag>();
	FBBMassMonsterMoveFragment& Move = BuildContext.AddFragment_GetRef<FBBMassMonsterMoveFragment>();
	Move.ArrivalTolerance = ArrivalTolerance;
	Move.RelocationDistance = RelocationDistance;
	BuildContext.AddFragment<FBBMassMonsterCollisionFragment>();
	// 소환할 때 캡슐 크기를 반영하고 표시 액터가 없는 몬스터도 회피에 참여시킨다.
	BuildContext.AddFragment<FAgentRadiusFragment>();
	BuildContext.AddFragment<FMassActorFragment>();
	if (CanUseLowMesh(LowMesh, LowAnimation))
		BuildContext.AddFragment_GetRef<FMassRepresentationAnimationFragment>().AnimData = LowAnimation;
}

// 원본 설정을 부모로 두고 소환 종류별로 한 번만 내장 Trait을 조합한다.
UMassEntityConfigAsset* UBBMassMonsterTrait::CreateRuntimeConfig(UObject& Owner, UMassEntityConfigAsset& Source, UClass* HighClass, float MaxMonsterSpeed) const
{
	// 별도 위치 갱신이나 스프링 처리가 기본 이동과 회전 결과를 덮어쓰지 않게 한다.
	if (Source.FindTrait(UMassSimpleMovementTrait::StaticClass()) || Source.FindTrait(USpringMovementTrait::StaticClass()))
	{
		KzLog::LogWarning(TEXT("Mass monsters require code-driven Movement without Simple Movement or Spring Movement. Config=%s"), *Source.GetPathName());
		return nullptr;
	}
	if (!FMath::IsFinite(ArrivalTolerance) || ArrivalTolerance < 0.0f)
	{
		KzLog::LogWarning(TEXT("Invalid monster arrival tolerance. Config=%s"), *Source.GetPathName());
		return nullptr;
	}
	if (!FMath::IsFinite(RelocationDistance) || RelocationDistance < 0.0f)
	{
		KzLog::LogWarning(TEXT("Invalid monster relocation distance. Config=%s"), *Source.GetPathName());
		return nullptr;
	}

	if (!IsLODValid(*this))
	{
		KzLog::LogWarning(TEXT("Invalid monster LOD distances, counts, filter or tick rates. Config=%s"), *Source.GetPathName());
		return nullptr;
	}

	// 같은 데이터를 제공하는 Trait을 중복 적용하거나 거리 전용 수집기로 시야 판정이 누락되는 것을 막는다.
	if (Source.FindTrait(UMassDistanceLODCollectorTrait::StaticClass()) || Source.FindTrait(UMassVisualizationTrait::StaticClass()) || Source.FindTrait(UMassSimulationLODTrait::StaticClass()))
	{
		KzLog::LogWarning(TEXT("Monster LOD is provided by BBMassMonsterTrait. Remove conflicting distance, simulation or visualization traits. Config=%s"), *Source.GetPathName());
		return nullptr;
	}

	// 서로 다른 표현 설정이 같은 템플릿 ID를 공유하지 않도록 새 소유자 기준으로 초기화한다.
	UMassEntityConfigAsset* Runtime = NewObject<UMassEntityConfigAsset>(&Owner, NAME_None, RF_Transient);
	FMassEntityConfig& Config = Runtime->GetMutableConfig();
	Config = FMassEntityConfig(*Runtime);
	Config.SetParentAsset(Source);

	// 원본에 지정된 엔진 Trait의 튜닝값을 우선하고 누락된 기능만 보충한다.
	if (!Source.FindTrait(UMassMovementTrait::StaticClass()))
	{
		auto* Movement = NewObject<UBBMassMonsterMovementTrait>(Runtime);
		Movement->Configure(MaxMonsterSpeed);
		Config.AddTrait(*Movement);
	}
	if (!Source.FindTrait(UMassSteeringTrait::StaticClass()))
		Config.AddTrait(*NewObject<UBBMassMonsterSteeringTrait>(Runtime));
	if (!Source.FindTrait(UMassSmoothOrientationTrait::StaticClass()))
		Config.AddTrait(*NewObject<UMassSmoothOrientationTrait>(Runtime));

	// 주변 몬스터를 엔진 격자에 등록하고 이동 중과 정지 중 모두 내장 회피를 사용한다.
	if (!Source.FindTrait(UMassNavigationObstacleTrait::StaticClass()))
		Config.AddTrait(*NewObject<UMassNavigationObstacleTrait>(Runtime));
	if (!Source.FindTrait(UMassObstacleAvoidanceTrait::StaticClass()))
		Config.AddTrait(*NewObject<UMassObstacleAvoidanceTrait>(Runtime));

	// 시뮬레이션 LOD 태그와 갱신 주기는 기존 설정을 유지한다.
	if (!Source.FindTrait(UMassLODCollectorTrait::StaticClass()))
		Config.AddTrait(*NewObject<UMassLODCollectorTrait>(Runtime));
	auto* Simulation = NewObject<UBBMassMonsterSimulationTrait>(Runtime);
	Simulation->Configure(SimulationLOD, VariableTick);
	Config.AddTrait(*Simulation);

	// 직접 좌표의 데이터 전용 소환은 시뮬레이션만 적용한다.
	if (!HighClass) return Runtime;

	// 표현 방식과 거리 계산을 분리해 등급별 액터 및 메시 설정은 두 모드가 공유한다.
	auto* Visual = UBBMassPlanarVisualizationTrait::Create(*Runtime, VisualizationLOD, bIgnoreHeightForVisualLOD);
	Visual->HighResTemplateActor = HighClass;
	Visual->Params.bKeepLowResActors = false;
	Visual->Params.LODRepresentation[EMassLOD::High] = EMassRepresentationType::HighResSpawnedActor;
	Visual->Params.LODRepresentation[EMassLOD::Off] = EMassRepresentationType::None;

	// 별도 저비용 클래스가 없을 때는 기존 액터로 계속 표현한다.
	UClass* LowClass = LowResTemplateActor.LoadSynchronous();
	if (IsValid(LowClass) && !LowClass->HasAnyClassFlags(CLASS_Abstract) && LowClass->IsChildOf(ABBMassMonsterBody::StaticClass()))
		Visual->LowResTemplateActor = LowClass;
	else if (!LowResTemplateActor.IsNull())
		KzLog::LogWarning(TEXT("Invalid low resolution actor, using high resolution actor. Config=%s"), *Source.GetPathName());

	const auto ActorType = Visual->LowResTemplateActor ? EMassRepresentationType::LowResSpawnedActor : EMassRepresentationType::HighResSpawnedActor;
	Visual->Params.LODRepresentation[EMassLOD::Medium] = ActorType;
	Visual->Params.LODRepresentation[EMassLOD::Low] = ActorType;
	if (CanUseLowMesh(LowMesh, LowAnimation))
	{
		Visual->SkinnedMeshInstanceDesc = LowMesh;
		Visual->Params.LODRepresentation[EMassLOD::Low] = EMassRepresentationType::SkinnedMeshInstance;
	}
	else if (!LowMesh.Meshes.IsEmpty())
		KzLog::LogWarning(TEXT("Invalid skinned mesh or animation provider, using actor at Low LOD. Config=%s"), *Source.GetPathName());

	Config.AddTrait(*Visual);
	return Runtime;
}
