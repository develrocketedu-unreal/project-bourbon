// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/Monster/Mass/BBMassMonsterSpawnManager.h"

#include "BBProtoSubsystem.h"
#include "Bourbon/Generated/Proto/BBMonsterStatsProto.h"

#include "Character/Monster/Mass/BBMassMonsterFragment.h"
#include "Character/Monster/Mass/BBMassMonsterMoveFragment.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"

#include "Mass/EntityFragments.h"//FTransformFragment
#include "MassEntityConfigAsset.h"//엔티티 설정 에셋
#include "MassEntityManager.h"//엔티티 및 Fragment 접근
#include "MassEntityTemplate.h"//엔티티 생성용 템플릿
#include "MassSpawnerSubsystem.h"//	엔티티 생성 및 제거

#include "Utilities/GameInstanceUtility.h"
#include "Utilities/KzLog.h"

// 소환 매니저의 기본 설정을 초기화한다.
ABBMassMonsterSpawnManager::ABBMassMonsterSpawnManager()
{
	// 소환 요청이 있을 때만 동작하므로 매 프레임 갱신을 사용하지 않는다.
	PrimaryActorTick.bCanEverTick = false;

	// 레벨에 배치할 수 있도록 루트 컴포넌트를 생성한다.
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("SpawnRoot")));

	// 기본 근접 몬스터 설정 항목을 준비한다.
	MonsterDefinitions.Add(EBBMonsterType::Melee);
}

// 현재 소환 요청을 처리할 수 있는 상태인지 확인한다.
bool ABBMassMonsterSpawnManager::CanSpawnMonsters() const
{
	// 게임 시작 이전의 소환 요청을 차단한다.
	if (!HasActorBegunPlay() && !IsActorBeginningPlay())
		return false;

	// 전체 회수 또는 매니저 파괴 중에는 생성하지 않는다.
	if (bIsClearingMonsters || IsActorBeingDestroyed())
		return false;

	// 서버 또는 싱글 플레이에서만 소환한다.
	if (!GetWorld() || !HasAuthority() || IsNetMode(NM_Client))
		return false;

	return true;
}
// ReSharper disable once CppParameterMayBeConst
// 스탯 테이블과 몬스터 생성 설정을 조회한다.
//적용할 스탯테이블 행번호, 스탯테이블기반 데이터,생성한 엔티티컨피그와 액터정보)
bool ABBMassMonsterSpawnManager::TryGetSpawnData(int32 StatsId, FBBMonsterStatsProto& OutStats, FBBMassMonsterDefinition& OutDefinition) const
{
	if (StatsId <= 0) return false;

	// 게임 인스턴스에서 Proto 서브시스템을 가져온다.
	const UBBProtoSubsystem* ProtoSubsystem = GameInstanceUtility::GetSubsystem<UBBProtoSubsystem>(GetWorld());
	if (!ProtoSubsystem) return false;

	// 지정한 ID의 몬스터 스탯을 조회한다.
	const FBBMonsterStatsProto* Stats = ProtoSubsystem->Get<FBBMonsterStatsProto>(StatsId);
	if (!Stats)
	{
		KzLog::LogWarning(TEXT("Monster stats not found. StatsId=%d"), StatsId);
		return false;
	}

	// 몬스터 종류에 대응하는 엔티티 설정을 찾는다.
	const EBBMonsterType MonsterType = Stats->GetMonsterType();
	if (MonsterType == EBBMonsterType::None) return false;

	const FBBMassMonsterDefinition* Definition = MonsterDefinitions.Find(MonsterType);
	if (!Definition || !IsValid(Definition->EntityConfig.Get()))
	{
		KzLog::LogWarning(TEXT("Invalid monster entity config. StatsId=%d"), StatsId);
		return false;
	}

	// 유효하지 않은 전투 능력치가 적용되는 것을 방지한다.
	if (!FMath::IsFinite(Stats->GetMaxHealth()) || Stats->GetMaxHealth() < 1.0f)
		return false;

	if (!FMath::IsFinite(Stats->GetAttackPower()) || Stats->GetAttackPower() < 0.0f)
		return false;

	if (Stats->GetDropExperience() < 0) return false;

	// 이동과 돌진 설정은 0 이상의 유한한 값만 허용한다.
	for (const float Value : {Stats->GetMoveSpeed(), Stats->GetStopDistance(), Stats->GetChargeSpeed(), Stats->GetChargeDistance()})
	{
		if (!FMath::IsFinite(Value) || Value < 0.0f) return false;
	}

	// 생성 과정에서 사용할 스탯과 설정을 복사한다.
	OutStats = *Stats;
	OutDefinition = *Definition;

	return true;
}

// ReSharper disable once CppMemberFunctionMayBeConst
// 엔티티를 생성하고 위치와 전투 및 이동 데이터를 초기화한다.
// 생성할 엔티티의 컨피그값, 엔티티에 적용할 스탯테이블데이터, 엔티티 소환 트랜스폼값
FMassEntityHandle ABBMassMonsterSpawnManager::CreateMonsterEntity(const UMassEntityConfigAsset& Config, const FBBMonsterStatsProto& Stats, const FTransform& SpawnTransform)
{
    if (!CanSpawnMonsters() || !SpawnTransform.IsValid())
        return {};

    // 현재 월드의 Mass Spawner를 가져온다.
    UWorld* World = GetWorld();
    UMassSpawnerSubsystem* Spawner = World->GetSubsystem<UMassSpawnerSubsystem>();
    if (!Spawner) return {};

    // Mass 처리 도중 즉시 엔티티를 생성하는 것을 방지한다.
    FMassEntityManager& Manager = Spawner->GetEntityManagerChecked();
    if (Manager.IsProcessing()) return {};

    // Entity Config를 기반으로 생성용 템플릿을 가져온다.
    const FMassEntityTemplate& MonsterTemplate = Config.GetOrCreateEntityTemplate(*World);
    if (!MonsterTemplate.IsValid()) return {};

    // 몬스터 생성에 필요한 Fragment가 모두 존재하는지 확인한다.
    const FMassEntityTemplateData& Data = MonsterTemplate.GetTemplateData();
    if (!Data.HasFragment<FTransformFragment>()) return {};
    if (!Data.HasFragment<FBBMassMonsterFragment>()) return {};
    if (!Data.HasFragment<FBBMassMonsterMoveFragment>()) return {};

    // 엔티티 한 마리를 생성하고 생성 컨텍스트를 유지한다.
    TArray<FMassEntityHandle> Created;
    auto Creation = Spawner->SpawnEntities(MonsterTemplate, 1, Created);
    if (Created.IsEmpty()) return {};

    const FMassEntityHandle Handle = Created[0];

    // 소환 위치와 회전을 설정한다.
    FTransformFragment& Pose = Manager.GetFragmentDataChecked<FTransformFragment>(Handle);
    Pose.SetTransform(SpawnTransform);

    // 스탯 테이블을 기반으로 전투 데이터를 초기화한다.
    FBBMassMonsterFragment& Monster = Manager.GetFragmentDataChecked<FBBMassMonsterFragment>(Handle);
    Monster.StatsId = Stats.GetId();
    Monster.MaxHealth = Stats.GetMaxHealth();
    Monster.CurrentHealth = Monster.MaxHealth;
    Monster.AttackPower = Stats.GetAttackPower();
    Monster.DropExperience = Stats.GetDropExperience();
    Monster.bHasAttackTicket = false;
    Monster.bPendingDespawn = false;

    // 이동 상태를 초기화하고 스탯 테이블의 이동 설정을 적용한다.
    FBBMassMonsterMoveFragment& Move = Manager.GetFragmentDataChecked<FBBMassMonsterMoveFragment>(Handle);
    Move = FBBMassMonsterMoveFragment{};
    Move.MoveSpeed = Stats.GetMoveSpeed();
    Move.StopDistance = Stats.GetStopDistance();
    Move.ChargeSpeed = Stats.GetChargeSpeed();
    Move.ChargeDistance = Stats.GetChargeDistance();

    // 초기화를 마친 뒤 생성 알림이 처리되도록 컨텍스트를 해제한다.
    Creation.Reset();

    // 생성 알림 처리 중 제거된 엔티티를 반환하지 않는다.
    if (!Manager.IsEntityActive(Handle)) return {};

    return Handle;
}
// 지정한 스탯과 위치로 몬스터 엔티티를 생성한다.
FMassEntityHandle ABBMassMonsterSpawnManager::SpawnMonster(int32 StatsId, const FTransform& SpawnTransform)
{
	if (!CanSpawnMonsters() || !SpawnTransform.IsValid())
		return {};

	// 생성 도중 전체 회수가 실행되는 상황을 확인하기 위해 세대를 저장한다.
	const uint32 RequestGeneration = DespawnGeneration;

	FBBMonsterStatsProto Stats;
	FBBMassMonsterDefinition Definition;

	// 스탯과 엔티티 생성 설정을 가져온다.
	if (!TryGetSpawnData(StatsId, Stats, Definition))
		return {};

	// 생성 도중 매니저가 제거되더라도 생성한 엔티티를 정리할 수 있게 한다.
	TWeakObjectPtr<UMassSpawnerSubsystem> Spawner = GetWorld()->GetSubsystem<UMassSpawnerSubsystem>();

	// 엔티티 생성 및 데이터 초기화
	const FMassEntityHandle Handle = CreateMonsterEntity(*Definition.EntityConfig, Stats, SpawnTransform);

	if (!Handle.IsSet()) return {};

	// 생성 이벤트에서 취소된 요청은 활성 목록에 등록하지 않는다.
	if (!IsValid(this) || !CanSpawnMonsters() || RequestGeneration != DespawnGeneration)
	{
		const TArray<FMassEntityHandle> Cancelled{Handle};

		if (Spawner.IsValid() && Spawner->GetEntityManagerChecked().IsEntityActive(Handle))
			Spawner->DestroyEntities(Cancelled);

		return {};
	}

	// 정상적으로 생성된 엔티티만 관리 목록에 등록한다.
	SpawnedMonsters.Add(Handle);

	return Handle;
}
// 현재 매니저가 소환한 유효한 몬스터인지 확인한다.
bool ABBMassMonsterSpawnManager::IsSpawnedMonster(FMassEntityHandle Handle) const
{
	// 다른 매니저의 엔티티와 이미 회수된 엔티티를 제외한다.
	if (!GetWorld() || !SpawnedMonsters.Contains(Handle))
		return false;

	UMassSpawnerSubsystem* Spawner = GetWorld()->GetSubsystem<UMassSpawnerSubsystem>();
	if (!Spawner) return false;

	// 해당 핸들의 엔티티가 실제로 존재하는지 검사한다.
	return Spawner->GetEntityManagerChecked().IsEntityActive(Handle);
}