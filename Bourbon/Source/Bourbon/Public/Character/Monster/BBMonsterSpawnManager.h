#pragma once

#include "CoreMinimal.h"
#include "Bourbon/Generated/Proto/BBProtoEnums.h"
#include "GameFramework/Actor.h"
#include "BBMonsterSpawnManager.generated.h"

class ABBBasicMonsterBase;
struct FBBMonsterStatsProto;

// 레벨 시작 시 매니저를 기준으로 한 위치에 몬스터 한 마리를 배치한다.
USTRUCT(BlueprintType)
struct BOURBON_API FBBMonsterSpawnPoint
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn", meta = (ClampMin = "1"))
	int32 StatsId = 200000;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn", meta = (MakeEditWidget = "true"))
	FTransform LocalTransform = FTransform::Identity;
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

	// 이 매니저가 소환한 몬스터 한 마리를 회수한다.
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Monster|Spawn")
	bool DespawnMonster(ABBBasicMonsterBase* Monster);

	// 다음 전투에 이전 개체가 남지 않도록 관리 중인 몬스터를 모두 회수한다.
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Monster|Spawn")
	void DespawnAllMonsters();

	// 목록을 복사하지 않고 현재 관리 중인 몬스터 수를 반환한다.
	UFUNCTION(BlueprintPure, Category = "Monster|Spawn")
	int32 GetSpawnedMonsterCount() const { return SpawnedMonsters.Num(); }

protected:
	// 레벨에 지정한 초기 스폰 지점마다 한 번씩 소환한다.
	virtual void BeginPlay() override;

	// 매니저가 제거될 때 소환한 몬스터와 종료 이벤트 연결을 정리한다.
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	// 풀 연동 전까지는 지연 생성으로 스탯을 적용한 뒤 플레이를 시작한다.
	ABBBasicMonsterBase* AcquireMonster(TSubclassOf<ABBBasicMonsterBase> MonsterClass, FBBMonsterStatsProto Stats, const FTransform& SpawnTransform);

	// 풀 연동 전까지는 회수한 몬스터를 월드에서 제거한다.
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
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn", meta = (AllowPrivateAccess = "true", TitleProperty = "StatsId"))
	TArray<FBBMonsterSpawnPoint> InitialSpawns;

	// 풀 연결 전까지 매니저가 소환에 성공한 개체를 직접 보관한다.
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Monster|Spawn", meta = (AllowPrivateAccess = "true"))
	TSet<TObjectPtr<ABBBasicMonsterBase>> SpawnedMonsters;

	bool bIsClearingMonsters = false;
};
