#include "BBMassEntity/Data/Traits/BBMassMonsterTrait.h"

#include "BBMassEntity/Representation/BBMassMonsterBody.h"
#include "BBMassEntity/Data/Traits/BBMassMonsterSimulationTrait.h"
#include "BBMassEntity/Data/Fragments/BBMassMonsterCollisionFragment.h"
#include "BBMassEntity/Data/Fragments/BBMassMonsterFragment.h"
#include "BBMassEntity/Data/Fragments/BBMassMonsterMoveFragment.h"
#include "Animation/AnimSequenceTransformProviderData.h"
#include "Engine/SkinnedAsset.h"
#include "Mass/EntityFragments.h"
#include "MassActorSubsystem.h"
#include "MassEntityConfigAsset.h"
#include "MassEntityTemplateRegistry.h"
#include "MassMovableVisualizationTrait.h"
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
	BuildContext.AddFragment<FBBMassMonsterMoveFragment>();
	BuildContext.AddFragment<FBBMassMonsterCollisionFragment>();
	BuildContext.AddFragment<FMassActorFragment>();
	if (CanUseLowMesh(LowMesh, LowAnimation))
		BuildContext.AddFragment_GetRef<FMassRepresentationAnimationFragment>().AnimData = LowAnimation;
}

// 원본 설정을 부모로 두고 소환 종류별로 한 번만 내장 Trait을 조합한다.
UMassEntityConfigAsset* UBBMassMonsterTrait::CreateRuntimeConfig(UObject& Owner, UMassEntityConfigAsset& Source, UClass* HighClass) const
{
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
	if (!Source.FindTrait(UMassLODCollectorTrait::StaticClass()))
		Config.AddTrait(*NewObject<UMassLODCollectorTrait>(Runtime));
	auto* Simulation = NewObject<UBBMassMonsterSimulationTrait>(Runtime);
	Simulation->Configure(SimulationLOD, VariableTick);
	Config.AddTrait(*Simulation);

	// 직접 좌표의 데이터 전용 소환은 시뮬레이션만 적용한다.
	if (!HighClass) return Runtime;

	auto* Visual = NewObject<UMassMovableVisualizationTrait>(Runtime);
	Visual->LODParams = VisualizationLOD;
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
