#pragma once

#include "CoreMinimal.h"
#include "Bourbon/Generated/Proto/BBProtoEnums.h"
#include "Character/Monster/Mass/BBMassMonsterFragment.h"
#include "Character/Monster/Mass/BBMassMonsterMoveFragment.h"
#include "Containers/Deque.h"
#include "Mass/EntityHandle.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/ObjectKey.h"
#include "BBMassMonsterSpawnSubsystem.generated.h"

class ABBMassMonsterBody;
class UMassActorSpawnerSubsystem;
class UMassEntityConfigAsset;
class UMassSpawnerSubsystem;
struct FMassEntityManager;
struct FMassEntityTemplate;

// 몬스터 종류별로 생성할 엔티티 구성과 바닥 검사에 사용할 캡슐을 지정한다.
USTRUCT(BlueprintType)
struct BOURBON_API FBBMassMonsterDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn")
	TSoftObjectPtr<UMassEntityConfigAsset> EntityConfig;

	// 표현 액터를 연결할 때 사용할 클래스다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn")
	TSoftClassPtr<AActor> BodyClass;
};

// 같은 몬스터를 쓰더라도 요청자마다 다른 소환 영역을 지정할 수 있다.
struct BOURBON_API FBBMassMonsterSpawnArea
{
	float MinSpawnRadius;
	float MaxSpawnRadius;
	float GroundSearchHeight;
	float SpawnClearance;
	int32 MaxSpawnAttempts;

	// 반경과 탐색 높이가 올바를 때만 주변 소환을 허용한다.
	bool IsValid() const;
};

// 설정과 표현 클래스가 같은 몬스터들이 월드 안에서 하나의 템플릿과 충돌 정보를 공유한다.
USTRUCT()
struct FBBMassCachedMonsterDefinition
{
	GENERATED_BODY()

	// 로드한 두 에셋을 월드 캐시가 유지하는 동안 GC에서 보호한다.
	UPROPERTY(Transient)
	TObjectPtr<UMassEntityConfigAsset> EntityConfig;

	UPROPERTY(Transient)
	TSubclassOf<ABBMassMonsterBody> BodyClass;

	TSharedPtr<const FMassEntityTemplate> EntityTemplate;
	FBBMassMonsterDefinition Source;
	float CapsuleRadius = 0.0f;
	float CapsuleHalfHeight = 0.0f;
	ECollisionChannel Channel = ECC_WorldStatic;
	FCollisionResponseContainer Responses;
};

// 요청을 보낸 액터에만 해당 배치의 생성 결과를 전달한다.
DECLARE_DELEGATE_ThreeParams(FBBMassMonsterSpawnResult, int64, int32, const TArray<FMassEntityHandle>&);

// 월드의 몬스터 초기값과 생성 대기열을 공유하고 요청자별로 생성한 엔티티를 추적한다.
UCLASS()
class BOURBON_API UBBMassMonsterSpawnSubsystem final : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	// 게임 월드에서만 소환 처리를 준비한다.
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

	// 엔진 Mass 서브시스템을 연결하고 월드에 한 번만 처리 콜백을 등록한다.
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// 월드가 종료되면 대기 요청과 에셋 참조를 해제한다.
	virtual void Deinitialize() override;

	// 요청자의 소환 설정을 등록하고 같은 에셋 조합은 기존 캐시를 재사용한다.
	bool RegisterSpawner(AActor& Requester, const TMap<EBBMonsterType, FBBMassMonsterDefinition>& Definitions, const FBBMassMonsterSpawnArea& Area, FBBMassMonsterSpawnResult OnCompleted);

	// 요청자가 종료될 때 해당 요청과 소환한 엔티티 및 표현 액터를 정리한다.
	void UnregisterSpawner(AActor& Requester);

	// 빈 좌표 목록은 플레이어 주변, 좌표 하나는 공통 위치, 여러 개는 개별 위치로 접수한다.
	int64 RequestSpawnMonsters(AActor& Requester, int32 StatsId, int32 SpawnCount, TConstArrayView<FTransform> SpawnTransforms = {});

	// 요청자가 소환한 엔티티 중 현재도 유효한 핸들인지 확인한다.
	bool IsSpawnedMonster(const AActor& Requester, FMassEntityHandle Handle) const;

private:
	friend class UBBMassMonsterDestroyObserver;

	// Proto에서 복사한 초기 상태만 저장해 스탯 행의 수명과 분리한다.
	struct FBBMassCachedMonster
	{
		EBBMonsterType Type = EBBMonsterType::None;
		FBBMassMonsterFragment Monster;
		FBBMassMonsterMoveFragment Move;
	};

	// 같은 스탯을 사용하는 몬스터도 소환 요청자별로 소유 관계를 관리한다.
	struct FBBMassSpawner
	{
		TMap<EBBMonsterType, int32> DefinitionIndices;
		FBBMassMonsterSpawnArea Area{};
		FBBMassMonsterSpawnResult OnCompleted;

		// 좌표 지정으로 생성한 엔티티 중에는 표현 액터가 없는 경우도 있다.
		TSet<FMassEntityHandle> SpawnedMonsters;
		TMap<FMassEntityHandle, TWeakObjectPtr<ABBMassMonsterBody>> BodyByEntity;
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

	// 엔티티를 일괄 생성하고 필요한 표현 액터까지 연결된 결과를 통지한다.
	void SpawnBatch(FBBMassMonsterSpawnRequest& Request);

	// 생성 콜백으로 월드나 요청자가 종료됐는지 확인하고 현재 등록 정보를 가져온다.
	FBBMassSpawner* FindActiveSpawner(TObjectKey<AActor> Requester);

	// 생성 알림 후에도 요청자가 소유한 엔티티에 표현 액터를 연결한다.
	void ConnectBodies(TObjectKey<AActor> Requester, TConstArrayView<FMassEntityHandle> Handles, TSubclassOf<ABBMassMonsterBody> BodyClass);

	// 지정한 엔티티에 사용할 몬스터 표현 액터를 확보한다.
	ABBMassMonsterBody* AcquireBody(FMassEntityHandle Handle, TSubclassOf<ABBMassMonsterBody> BodyClass, const FTransform& SpawnTransform);

	// 완료 통지 직전에 엔티티와 표현 액터의 양방향 연결을 확인한다.
	bool IsBodyConnected(const FBBMassSpawner& Spawner, FMassEntityHandle Handle) const;

	// 소유 관계를 끊은 액터를 Mass 액터 스포너에 반환한다.
	void ReleaseBody(ABBMassMonsterBody* Body);

	// 외부에서 액터를 먼저 종료하면 연결된 엔티티만 제거 예약한다.
	UFUNCTION()
	void HandleBodyEndPlay(AActor* Actor, EEndPlayReason::Type EndPlayReason);

	// Mass가 먼저 엔티티를 제거하면 해당 소환 기록과 표현 액터만 회수한다.
	void HandleEntitiesDestroyed(const FMassEntityManager& SourceManager, TConstArrayView<FMassEntityHandle> Handles);

	UPROPERTY(Transient)
	TObjectPtr<UMassSpawnerSubsystem> MassSpawner;

	UPROPERTY(Transient)
	TObjectPtr<UMassActorSpawnerSubsystem> ActorSpawner;

	// 매니저가 사라져도 같은 월드의 다른 요청자가 설정을 계속 사용할 수 있다.
	UPROPERTY(Transient)
	TArray<FBBMassCachedMonsterDefinition> CachedDefinitions;

	TSharedPtr<FMassEntityManager> EntityManager;
	TMap<int32, FBBMassCachedMonster> MonstersByStatsId;
	TMap<TObjectKey<AActor>, FBBMassSpawner> Spawners;
	TDeque<FBBMassMonsterSpawnRequest> PendingRequests;
	int64 LastRequestId = 0;
	bool bProcessingQueue = false;
};
