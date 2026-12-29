#pragma once

#include "CoreMinimal.h"
#include "Bourbon/Generated/Proto/BBProtoEnums.h"
#include "GameFramework/Actor.h"
#include "UObject/ObjectKey.h"
#include "BBMonsterSpawnManager.generated.h"

class ABBBasicMonsterBase;
struct FBBMonsterStatsProto;

// 기존 레벨의 스탯 ID를 유지하고 소환 위치는 플레이어를 기준으로 매번 결정한다.
USTRUCT(BlueprintType)
struct BOURBON_API FBBMonsterSpawnPoint
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn", meta = (ClampMin = "1"))
	int32 StatsId = 200000;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn", meta = (ClampMin = "0"))
	int32 SpawnCount = 1;
};

// 스탯에 맞는 몬스터를 소환하고 이 매니저가 생성한 개체만 추적한다.
UCLASS(Blueprintable)
class BOURBON_API ABBMonsterSpawnManager : public AActor
{
	GENERATED_BODY()

public:
	// 레벨에 배치할 기준점을 만들고 매 프레임 갱신을 끈다.
	ABBMonsterSpawnManager();

	// 스탯 ID에 맞는 몬스터를 월드 좌표에 소환하고 실패하면 nullptr을 반환한다.
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Monster|Spawn", meta = (UnsafeDuringActorConstruction = "true"))
	ABBBasicMonsterBase* SpawnMonster(int32 StatsId, const FTransform& SpawnTransform);

	// 지정한 스탯의 몬스터를 플레이어 주변의 유효한 바닥에 소환한다.
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Monster|Spawn", meta = (UnsafeDuringActorConstruction = "true"))
	ABBBasicMonsterBase* SpawnMonsterNearPlayer(int32 StatsId);

	// 초기 수량과 별개로 스탯별 가중치를 적용해 플레이어 주변에 한 마리를 소환한다.
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Monster|Spawn", meta = (UnsafeDuringActorConstruction = "true"))
	ABBBasicMonsterBase* SpawnRandomMonster();

	// 이 매니저가 소환한 몬스터 한 마리를 회수한다.
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Monster|Spawn")
	bool DespawnMonster(ABBBasicMonsterBase* Monster);

	// 다음 전투에 이전 개체가 남지 않도록 관리 중인 몬스터를 모두 회수한다.
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Monster|Spawn")
	void DespawnAllMonsters();

	// 목록을 복사하지 않고 현재 관리 중인 몬스터 수를 반환한다.
	UFUNCTION(BlueprintPure, Category = "Monster|Spawn")
	int32 GetSpawnedMonsterCount() const { return SpawnedMonsters.Num(); }

	// 재사용을 기다리는 비활성 몬스터 수를 반환한다.
	UFUNCTION(BlueprintPure, Category = "Monster|Spawn")
	int32 GetPooledMonsterCount() const { return PooledMonsters.Num(); }

protected:
	// 같은 스탯의 초기 수량을 합산하고 플레이어가 준비되면 소환을 시작한다.
	virtual void BeginPlay() override;

	// 매니저가 제거될 때 소환한 몬스터와 종료 이벤트 연결을 정리한다.
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	// 초기 수량이 남은 스탯 중에서 다음 소환 대상을 추첨한다.
	void SpawnInitialMonsters();

	// 후보별 우선순위를 가중치로 사용하고 수량은 추첨 확률에 곱하지 않는다.
	int32 ChooseStatsId(const TMap<int32, int64>& Candidates) const;

	// 플레이 중인 서버 또는 싱글 플레이에서만 소환 요청을 허용한다.
	bool CanSpawnMonsters() const;

	// 지정한 스탯 행과 해당 종류에 연결된 몬스터 클래스를 함께 확인한다.
	bool TryGetSpawnData(int32 StatsId, FBBMonsterStatsProto& OutStats, TSubclassOf<ABBBasicMonsterBase>& OutMonsterClass) const;

	// 플레이어 주위 고리 안에서 몬스터 캡슐이 놓일 수 있는 위치를 찾는다.
	bool TryFindSpawnTransform(const APawn& PlayerPawn, const ABBBasicMonsterBase& MonsterDefaults, FTransform& OutTransform) const;

	// 같은 클래스의 대기 개체를 먼저 꺼내고 없을 때만 지연 생성한다.
	ABBBasicMonsterBase* AcquireMonster(TSubclassOf<ABBBasicMonsterBase> MonsterClass, const FBBMonsterStatsProto& Stats, const FTransform& SpawnTransform, ESpawnActorCollisionHandlingMethod CollisionHandling);

	// 전투에서 빠진 몬스터를 다음 소환을 위해 클래스별로 보관한다.
	bool ReleaseMonster(ABBBasicMonsterBase* Monster);

	// 관리 목록과 종료 이벤트에 같은 개체를 등록한다.
	void TrackMonster(ABBBasicMonsterBase* Monster);

	// 외부에서 제거되거나 레벨을 떠난 몬스터도 관리 목록에서 제외한다.
	UFUNCTION()
	void OnMonsterEndPlay(AActor* EndedActor, EEndPlayReason::Type EndPlayReason);

	// 같은 종류의 여러 스탯 행이 하나의 블루프린트 클래스를 공유할 수 있다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn", meta = (AllowPrivateAccess = "true"))
	TMap<EBBMonsterType, TSubclassOf<ABBBasicMonsterBase>> MonsterClasses;

	// 비워 두면 외부의 스폰 요청만 처리한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn", meta = (AllowPrivateAccess = "true", TitleProperty = "{StatsId} x {SpawnCount}"))
	TArray<FBBMonsterSpawnPoint> InitialSpawns;

	// 키는 스탯 ID, 값은 상대 가중치다. 지정하지 않은 스탯은 가중치 1을 사용한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn", meta = (AllowPrivateAccess = "true"))
	TMap<int32, int32> SpawnPriorities;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ForceUnits = "cm"))
	float MinSpawnRadius = 800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ForceUnits = "cm"))
	float MaxSpawnRadius = 1200.0f;

	// 플레이어 높이에서 위아래로 바닥을 검사할 거리다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn", meta = (AllowPrivateAccess = "true", ClampMin = "1.0", ForceUnits = "cm"))
	float GroundSearchHeight = 500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ForceUnits = "cm"))
	float SpawnClearance = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn", meta = (AllowPrivateAccess = "true", ClampMin = "1"))
	int32 InitialSpawnsPerFrame = 64;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn", meta = (AllowPrivateAccess = "true", ClampMin = "1", ClampMax = "64"))
	int32 MaxSpawnAttempts = 12;

	// 전투 중인 개체만 개수 조회와 일괄 회수 대상에 포함한다.
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Monster|Spawn", meta = (AllowPrivateAccess = "true"))
	TSet<TObjectPtr<ABBBasicMonsterBase>> SpawnedMonsters;

	// 클래스가 같은 개체끼리만 재사용하고 실제 액터 수명은 월드가 관리한다.
	TMultiMap<TObjectKey<UClass>, TObjectKey<ABBBasicMonsterBase>> PooledMonsters;
	TMap<int32, int64> RemainingCounts;
	FTimerHandle InitialSpawnTimer;
	// 생성 이벤트 안에서 일괄 회수가 끝나도 이전 요청이 다시 등록되지 않게 한다.
	uint32 DespawnGeneration = 0;
	bool bIsClearingMonsters = false;
};
