#include "Character/Monster/BBMonsterSpawnManager.h"

#include "BBProtoSubsystem.h"
#include "Bourbon/Generated/Proto/BBMonsterStatsProto.h"
#include "Character/Monster/BBBasicMonsterBase.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Utilities/GameInstanceUtility.h"
#include "Utilities/KzLog.h"

// 레벨에 배치할 기준점을 만들고 매 프레임 갱신을 끈다.
ABBMonsterSpawnManager::ABBMonsterSpawnManager()
{
	// 스폰 요청과 몬스터 종료 이벤트만으로 목록을 유지한다.
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("SpawnRoot")));

	// 레벨에서 사용할 근접 몬스터 블루프린트를 지정할 수 있도록 항목만 준비한다.
	MonsterClasses.Add(EBBMonsterType::Melee);
}

// 레벨에 지정한 초기 스폰 지점마다 한 번씩 소환한다.
void ABBMonsterSpawnManager::BeginPlay()
{
	Super::BeginPlay();

	// 매니저를 옮기거나 회전하면 초기 배치도 함께 바뀌도록 월드 좌표로 변환한다.
	for (const FBBMonsterSpawnPoint& SpawnPoint : InitialSpawns)
		SpawnMonster(SpawnPoint.StatsId, SpawnPoint.LocalTransform * GetActorTransform());
}

// 스탯 ID에 맞는 몬스터를 월드 좌표에 소환하고 실패하면 nullptr을 반환한다.
ABBBasicMonsterBase* ABBMonsterSpawnManager::SpawnMonster(int32 StatsId, const FTransform& SpawnTransform)
{
	// 플레이 시작 전에 파괴된 액터는 EndPlay가 호출되지 않아 목록에서 빠질 수 없다.
	if (!HasActorBegunPlay() && !IsActorBeginningPlay())
		return nullptr;
	if (bIsClearingMonsters || IsActorBeingDestroyed())
		return nullptr;

	// 레벨에 배치된 매니저가 클라이언트에서도 중복 소환하지 않게 한다.
	UWorld* World = GetWorld();
	if (!World || !HasAuthority() || IsNetMode(NM_Client))
		return nullptr;
	if (StatsId <= 0 || !SpawnTransform.IsValid()) return nullptr;

	// 테이블을 다시 불러오면 기존 행의 주소가 바뀔 수 있으므로 요청마다 조회한다.
	const UBBProtoSubsystem* ProtoSubsystem = GameInstanceUtility::GetSubsystem<UBBProtoSubsystem>(World);
	if (!ProtoSubsystem) return nullptr;
	const FBBMonsterStatsProto* Stats = ProtoSubsystem->Get<FBBMonsterStatsProto>(StatsId);
	if (!Stats)
	{
		KzLog::LogWarning(TEXT("Monster stats not found. StatsId=%d"), StatsId);
		return nullptr;
	}

	// 설정이 빠진 종류를 다른 몬스터로 대체하지 않도록 생성 전에 확인한다.
	const EBBMonsterType MonsterType = Stats->GetMonsterType();
	const TSubclassOf<ABBBasicMonsterBase> MonsterClass = MonsterClasses.FindRef(MonsterType);
	if (MonsterType == EBBMonsterType::None || !MonsterClass || MonsterClass->HasAnyClassFlags(CLASS_Abstract))
	{
		KzLog::LogWarning(TEXT("Invalid monster class. StatsId=%d, Type=%s"), StatsId, *UEnum::GetValueAsString(MonsterType));
		return nullptr;
	}

	// 생성 이벤트에서 테이블을 다시 불러와도 요청한 값이 유지되도록 스탯을 복사해 전달한다.
	ABBBasicMonsterBase* Monster = AcquireMonster(MonsterClass, *Stats, SpawnTransform);
	if (!Monster) return nullptr;

	// 몬스터의 BeginPlay에서 매니저가 제거됐다면 관리할 수 없는 개체를 남기지 않는다.
	if (!IsValid(this) || IsActorBeingDestroyed())
	{
		ReleaseMonster(Monster);
		return nullptr;
	}

	TrackMonster(Monster);
	return Monster;
}

// 풀 연동 전까지는 지연 생성으로 스탯을 적용한 뒤 플레이를 시작한다.
ABBBasicMonsterBase* ABBMonsterSpawnManager::AcquireMonster(TSubclassOf<ABBBasicMonsterBase> MonsterClass, FBBMonsterStatsProto Stats, const FTransform& SpawnTransform)
{
	// 매니저를 소유자로 지정해 같은 레벨에 생성하고 BeginPlay 전에 스탯을 전달한다.
	ABBBasicMonsterBase* Monster = GetWorld()->SpawnActorDeferred<ABBBasicMonsterBase>(MonsterClass, SpawnTransform, this);
	if (!IsValid(Monster)) return nullptr;
	if (!Monster->TryApplySpawnData(Stats))
	{
		KzLog::LogWarning(TEXT("Failed to apply monster stats. StatsId=%d"), Stats.GetId());
		Monster->Destroy();
		return nullptr;
	}

	// 충돌 검사나 블루프린트 초기화 중 제거된 개체는 호출자에게 넘기지 않는다.
	Monster->FinishSpawning(SpawnTransform);
	if (!IsValid(Monster)) return nullptr;
	return Monster;
}

// 관리 목록과 종료 이벤트에 같은 개체를 등록한다.
void ABBMonsterSpawnManager::TrackMonster(ABBBasicMonsterBase* Monster)
{
	// 매니저를 거치지 않고 제거되는 경우에도 목록을 갱신한다.
	SpawnedMonsters.Add(Monster);
	Monster->OnEndPlay.AddUniqueDynamic(this, &ABBMonsterSpawnManager::OnMonsterEndPlay);
}

// 이 매니저가 소환한 몬스터 한 마리를 회수한다.
bool ABBMonsterSpawnManager::DespawnMonster(ABBBasicMonsterBase* Monster)
{
	// 직접 배치된 몬스터와 다른 매니저의 개체는 회수하지 않는다.
	if (!IsValid(Monster) || Monster->IsActorBeingDestroyed())
		return false;
	if (!SpawnedMonsters.Remove(Monster)) return false;

	// 회수 중 종료 이벤트가 발생해도 같은 개체가 두 번 처리되지 않게 한다.
	Monster->OnEndPlay.RemoveDynamic(this, &ABBMonsterSpawnManager::OnMonsterEndPlay);
	if (!ReleaseMonster(Monster))
	{
		// 회수에 실패한 개체는 여전히 월드에 있으므로 관리 대상으로 복구한다.
		TrackMonster(Monster);
		return false;
	}
	return true;
}

// 풀 연동 전까지는 회수한 몬스터를 월드에서 제거한다.
bool ABBMonsterSpawnManager::ReleaseMonster(ABBBasicMonsterBase* Monster)
{
	return Monster->Destroy();
}

// 다음 전투에 이전 개체가 남지 않도록 관리 중인 몬스터를 모두 회수한다.
void ABBMonsterSpawnManager::DespawnAllMonsters()
{
	if (bIsClearingMonsters) return;

	// 종료 이벤트가 다른 개체를 제거해도 순회가 깨지지 않도록 시작 시점의 목록을 사용한다.
	TGuardValue<bool> ClearingGuard(bIsClearingMonsters, true);
	for (ABBBasicMonsterBase* Monster : SpawnedMonsters.Array())
		DespawnMonster(Monster);
}

// 외부에서 제거되거나 레벨을 떠난 몬스터도 관리 목록에서 제외한다.
void ABBMonsterSpawnManager::OnMonsterEndPlay(AActor* EndedActor, EEndPlayReason::Type EndPlayReason)
{
	// 스트리밍으로 다시 들어오는 개체에 이전 매니저의 연결이 남지 않게 한다.
	EndedActor->OnEndPlay.RemoveDynamic(this, &ABBMonsterSpawnManager::OnMonsterEndPlay);
	SpawnedMonsters.Remove(CastChecked<ABBBasicMonsterBase>(EndedActor));
}

// 매니저가 제거될 때 소환한 몬스터와 종료 이벤트 연결을 정리한다.
void ABBMonsterSpawnManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 몬스터의 종료 이벤트에서 매니저가 파괴돼도 진행 중인 일괄 회수가 나머지 개체를 처리한다.
	if (bIsClearingMonsters)
	{
		Super::EndPlay(EndPlayReason);
		return;
	}

	// 월드 전체가 종료될 때는 엔진이 각 액터의 종료를 처리하므로 중복 제거하지 않는다.
	if (EndPlayReason == EEndPlayReason::Destroyed || EndPlayReason == EEndPlayReason::RemovedFromWorld)
		DespawnAllMonsters();

	// 월드 종료 또는 회수 실패로 남은 연결도 정리하고 종료 이벤트에서 새 소환을 막는다.
	TGuardValue<bool> ClearingGuard(bIsClearingMonsters, true);
	for (ABBBasicMonsterBase* Monster : SpawnedMonsters)
	{
		if (IsValid(Monster))
			Monster->OnEndPlay.RemoveDynamic(this, &ABBMonsterSpawnManager::OnMonsterEndPlay);
	}
	SpawnedMonsters.Reset();
	Super::EndPlay(EndPlayReason);
}
