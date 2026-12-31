#pragma once

#include "CoreMinimal.h"
#include "BBMassEntity/Data/Config/BBMassMonsterDefinition.h"
#include "BBMassEntity/Data/Config/BBMassMonsterSpawnArea.h"
#include "BBMassEntity/Data/Fragments/BBMassMonsterCollisionFragment.h"
#include "BBMassEntity/Data/Fragments/BBMassMonsterFragment.h"
#include "Bourbon/Generated/Proto/BBProtoEnums.h"
#include "Containers/Deque.h"
#include "Mass/EntityHandle.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/ObjectKey.h"
#include "Utilities/SubsystemGetter.h"
#include "BBMassMonsterSpawnSubsystem.generated.h"

class UMassEntityConfigAsset;
class UMassSpawnerSubsystem;
struct FBBMassMonsterMoveFragment;
struct FCollisionQueryParams;
struct FMassEntityManager;
struct FMassEntityTemplate;

// 설정과 표현 클래스가 같은 몬스터들이 월드 안에서 하나의 템플릿과 충돌 정보를 공유한다.
USTRUCT()
struct FBBMassCachedMonsterDefinition
{
	GENERATED_BODY()

	// 원본 설정과 표현 클래스는 생성한 자식 Config가 붙잡아 둔다.
	UPROPERTY(Transient)
	TObjectPtr<UMassEntityConfigAsset> EntityConfig;

	TSharedPtr<const FMassEntityTemplate> EntityTemplate;
	FBBMassMonsterDefinition Source;
	FBBMassMonsterCollisionFragment Collision;
};

// 요청을 보낸 액터에만 해당 배치의 생성 결과를 전달한다.
DECLARE_DELEGATE_ThreeParams(FBBMassMonsterSpawnResult, int64, int32, const TArray<FMassEntityHandle>&);

// 월드의 몬스터 초기값과 생성 대기열을 공유하고 요청자별로 생성한 엔티티를 추적한다.
UCLASS()
class BOURBON_API UBBMassMonsterSpawnSubsystem final : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	SUBSYSTEM_GETTER()

	// 게임 월드에서만 소환 처리를 준비한다.
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

	// 엔진 Mass 서브시스템을 연결하고 월드에 한 번만 처리 콜백을 등록한다.
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// 월드가 종료되면 대기 요청과 에셋 참조를 해제한다.
	virtual void Deinitialize() override;

	// 요청자의 소환 설정을 등록하고 같은 에셋 조합은 기존 캐시를 재사용한다.
	bool RegisterSpawner(AActor& Requester, const TMap<EBBMonsterType, FBBMassMonsterDefinition>& Definitions, const FBBMassMonsterSpawnArea& Area, FBBMassMonsterSpawnResult OnCompleted);

	// 요청자가 종료될 때 해당 요청과 엔티티를 정리하고 표현 회수는 Mass에 맡긴다.
	void UnregisterSpawner(AActor& Requester);

	// 빈 좌표 목록은 플레이어 주변, 좌표 하나는 공통 위치, 여러 개는 개별 위치로 접수한다.
	int64 RequestSpawnMonsters(AActor& Requester, int32 StatsId, int32 SpawnCount, TConstArrayView<FTransform> SpawnTransforms = {});

	// 요청자가 소환한 엔티티 중 현재도 유효한 핸들인지 확인한다.
	bool IsSpawnedMonster(const AActor& Requester, FMassEntityHandle Handle) const;

	// 표현 등급과 무관하게 요청자의 살아 있는 몬스터 캡슐과 교차하는 핸들을 반환한다.
	bool FindMonstersInSweep(const AActor& Requester, const FVector& Start, const FVector& End, float Radius, TArray<FMassEntityHandle>& Handles) const;

private:
	friend class UBBMassMonsterDestroyObserver;
	friend class UBBMassMonsterRelocationProcessor;

	// Proto에서 복사한 초기 상태만 저장해 스탯 행의 수명과 분리한다.
	struct FBBMassCachedMonster
	{
		EBBMonsterType Type = EBBMonsterType::None;
		FBBMassMonsterFragment Monster;
		float MoveSpeed = 0.0f;
		float StopDistance = 0.0f;
	};

	// 같은 스탯을 사용하는 몬스터도 소환 요청자별로 소유 관계를 관리한다.
	struct FBBMassSpawner
	{
		TMap<EBBMonsterType, int32> DefinitionIndices;
		FBBMassMonsterSpawnArea Area{};
		FBBMassMonsterSpawnResult OnCompleted;

		// 표현 등급과 무관하게 생성된 엔티티를 추적한다.
		TSet<FMassEntityHandle> SpawnedMonsters;
	};

	struct FBBMassMonsterSpawnRequest
	{
		TObjectKey<AActor> Requester;
		int64 RequestId = 0;
		int32 StatsId = 0;
		int32 SpawnCount = 0;
		// 공통 좌표는 수량과 무관하게 하나만 저장한다.
		TArray<FTransform, TInlineAllocator<1>> Transforms;
	};

	// 첫 등록 시 전투와 이동에 사용할 스탯 행을 월드 캐시에 복사한다.
	void CacheMonsterStats();

	// 에셋 조합별로 템플릿과 표현 클래스의 캡슐을 한 번만 준비한다.
	int32 FindOrCacheDefinition(const FBBMassMonsterDefinition& Definition);

	// 현재 월드의 Mass 작업이 끝났을 때 기존 대기 요청만 순서대로 꺼낸다.
	void ProcessSpawnQueue(UWorld* TickedWorld, ELevelTick TickType, float DeltaSeconds);

	// 요청자의 영역과 몬스터 캡슐을 사용해 플레이어 주변의 소환 위치를 찾는다.
	void FindSpawnTransforms(const FBBMassMonsterSpawnArea& Area, const FBBMassCachedMonsterDefinition& Definition, FBBMassMonsterSpawnRequest& Request) const;

	// 원래 소환자의 반경과 지면 검사 설정을 사용해 플레이어 전방에서 이동할 위치를 찾는다.
	bool TryFindRelocationTransform(const FBBMassMonsterMoveFragment& Move, const FBBMassMonsterCollisionFragment& Collision, const FVector& Scale, const FVector& Center, const FVector& Forward, const FCollisionQueryParams& Query, FTransform& OutTransform) const;

	// 생성 옵저버가 처리된 이후에도 활성 상태인 엔티티만 통지한다.
	void SpawnBatch(FBBMassMonsterSpawnRequest& Request);

	// 파괴되는 엔티티를 소환 기록에서 제거한다.
	void HandleEntitiesDestroyed(const FMassEntityManager& SourceManager, TConstArrayView<FMassEntityHandle> Handles);

	UPROPERTY(Transient)
	TObjectPtr<UMassSpawnerSubsystem> MassSpawner;

	// 매니저가 사라져도 같은 월드의 다른 요청자가 설정을 계속 사용할 수 있다.
	UPROPERTY(Transient)
	TArray<FBBMassCachedMonsterDefinition> CachedDefinitions;

	TSharedPtr<FMassEntityManager> EntityManager;
	TMap<int32, FBBMassCachedMonster> MonstersByStatsId;
	// 내장 Movement의 공통 속도 상한을 결정할 때만 사용한다.
	float MaxCachedMoveSpeed = 0.0f;
	TMap<TObjectKey<AActor>, FBBMassSpawner> Spawners;
	TDeque<FBBMassMonsterSpawnRequest> PendingRequests;
	int64 LastRequestId = 0;
	bool bProcessingQueue = false;
};
