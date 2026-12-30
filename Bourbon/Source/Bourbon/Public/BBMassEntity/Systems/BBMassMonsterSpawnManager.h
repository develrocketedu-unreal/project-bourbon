#pragma once

#include "CoreMinimal.h"
#include "BBMassEntity/Data/Config/BBMassInitialSpawn.h"
#include "BBMassEntity/Data/Config/BBMassMonsterDefinition.h"
#include "Bourbon/Generated/Proto/BBProtoEnums.h"
#include "GameFramework/Actor.h"
#include "Mass/EntityHandle.h"
#include "BBMassMonsterSpawnManager.generated.h"

class UBBMassMonsterSpawnSubsystem;

// 반환된 요청 번호로 접수한 요청과 최종 생성된 핸들 목록을 연결한다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FBBMassMonsterSpawnCompleted, int64, RequestId, int32, StatsId, const TArray<FMassEntityHandle>&, Handles);

// 레벨별 소환 설정과 초기 목록을 보관하고 월드 서브시스템에 생성을 요청한다.
UCLASS(Blueprintable)
class BOURBON_API ABBMassMonsterSpawnManager : public AActor
{
	GENERATED_BODY()

public:
	// 레벨 배치용 루트와 기본 근접형 엔티티 설정을 준비한다.
	ABBMassMonsterSpawnManager();

	// 지정 위치에 한 마리를 요청하고 접수 실패 시 0을 반환한다.
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Monster|Spawn")
	int64 RequestSpawnMonster(int32 StatsId, const FTransform& SpawnTransform);

	// 같은 위치에 지정 수량을 한 번에 생성하도록 요청하고 접수 실패 시 0을 반환한다.
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Monster|Spawn")
	int64 RequestSpawnMonsters(int32 StatsId, int32 SpawnCount, const FTransform& SpawnTransform);

	// 좌표를 생략하면 큐 처리 시점의 플레이어 주변에서 각 몬스터의 위치를 찾는다.
	int64 RequestSpawnMonsters(int32 StatsId, int32 SpawnCount);

	// 블루프린트에서는 같은 이름의 기존 좌표 지정 노드와 구분해 무작위 소환을 요청한다.
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Monster|Spawn")
	int64 RequestSpawnMonstersNearPlayer(int32 StatsId, int32 SpawnCount);

	// 위치마다 한 마리씩 한 번에 생성하도록 요청하고 접수 실패 시 0을 반환한다.
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Monster|Spawn")
	int64 RequestSpawnMonstersAtTransforms(int32 StatsId, const TArray<FTransform>& SpawnTransforms);

	// 이 매니저가 소환한 엔티티 중 현재도 유효한 핸들인지 확인한다.
	UFUNCTION(BlueprintPure, Category = "Monster|Spawn")
	bool IsSpawnedMonster(FMassEntityHandle Handle) const;

	// 시작점과 끝점이 같으면 구 검사다. Mass 처리 중에는 조회하지 않고 false를 반환한다.
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Monster|Collision")
	bool FindMonstersInSweep(FVector Start, FVector End, float Radius, TArray<FMassEntityHandle>& Handles) const;

	// 생성 알림이 끝난 뒤에도 유효한 엔티티만 요청별로 전달한다.
	UPROPERTY(BlueprintAssignable, Category = "Monster|Spawn")
	FBBMassMonsterSpawnCompleted OnSpawnCompleted;

	// 플레이어의 수평 위치를 중심으로 무작위 소환을 허용할 영역을 지정한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn Area", meta = (ClampMin = "0.0", ForceUnits = "cm"))
	float MinSpawnRadius = 800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn Area", meta = (ClampMin = "0.0", ForceUnits = "cm"))
	float MaxSpawnRadius = 1200.0f;

	// 플레이어 높이에서 위아래로 바닥을 검사할 거리다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn Area", meta = (ClampMin = "1.0", ForceUnits = "cm"))
	float GroundSearchHeight = 500.0f;

	// 바닥에 닿은 캡슐을 위로 띄워 소환 직후의 관통을 피한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn Area", meta = (ClampMin = "0.0", ForceUnits = "cm"))
	float SpawnClearance = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn Area", meta = (ClampMin = "1", ClampMax = "64"))
	int32 MaxSpawnAttempts = 12;

protected:
	// 블루프린트의 첫 요청 전에 레벨 설정을 등록하고 초기 소환을 준비한다.
	virtual void BeginPlay() override;

	// 매니저가 제거될 때 대기 요청을 취소하고 소유 엔티티만 정리한다.
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn")
	TMap<EBBMonsterType, FBBMassMonsterDefinition> MonsterDefinitions;

	// 목록을 비우면 외부 소환 요청만 처리한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn", meta = (TitleProperty = "{StatsId} x {SpawnCount}"))
	TArray<FBBMassInitialSpawn> InitialSpawns;

	// PIE에서 별도의 이벤트 연결 없이 마지막 요청의 실제 생성 수를 확인한다.
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Monster|Spawn")
	int32 LastSpawnedCount = 0;

private:
	// 플레이어가 준비되면 초기 목록을 한 번만 요청한다.
	void RequestInitialSpawns();

	// 이 매니저가 요청한 배치의 결과만 블루프린트로 전달한다.
	void HandleSpawnCompleted(int64 RequestId, int32 StatsId, const TArray<FMassEntityHandle>& Handles);

	UPROPERTY(Transient)
	TObjectPtr<UBBMassMonsterSpawnSubsystem> SpawnSubsystem;

	FTimerHandle InitialSpawnTimer;
};
