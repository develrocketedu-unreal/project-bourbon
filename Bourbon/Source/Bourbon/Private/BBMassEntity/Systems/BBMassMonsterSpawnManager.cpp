#include "BBMassEntity/Systems/BBMassMonsterSpawnManager.h"

#include "BBMassEntity/Systems/BBMassMonsterSpawnSubsystem.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "MassEntityConfigAsset.h"
#include "TimerManager.h"
#include "Utilities/KzLog.h"

// 레벨 배치용 루트와 기본 근접형 엔티티 설정을 준비한다.
ABBMassMonsterSpawnManager::ABBMassMonsterSpawnManager()
{
	// 소환 처리는 월드 서브시스템이 담당하므로 액터 틱은 필요 없다.
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("SpawnRoot")));

	// 일반 근접형 몬스터의 기본 설정과 표현 클래스는 Soldier11을 사용한다.
	FBBMassMonsterDefinition& Melee = MonsterDefinitions.Add(EBBMonsterType::Melee);
	Melee.EntityConfig = TSoftObjectPtr<UMassEntityConfigAsset>(FSoftObjectPath(TEXT("/Game/Blueprints/Character/Monster/Mass/Soldier11/DA_MassSoldier11.DA_MassSoldier11")));
	Melee.BodyClass = TSoftClassPtr<AActor>(FSoftObjectPath(TEXT("/Game/Blueprints/Character/Monster/Mass/Soldier11/BP_MassSoldier11.BP_MassSoldier11_C")));
}

// 블루프린트의 첫 요청 전에 레벨 설정을 등록하고 초기 소환을 준비한다.
void ABBMassMonsterSpawnManager::BeginPlay()
{
	UWorld* World = GetWorld();
	if (World && HasAuthority() && !World->IsNetMode(NM_Client))
	{
		// 에디터 설정만 전달하고 스탯, 템플릿과 생성된 엔티티는 월드에서 관리한다.
		const FBBMassMonsterSpawnArea Area{MinSpawnRadius, MaxSpawnRadius, GroundSearchHeight, SpawnClearance, MaxSpawnAttempts};
		UBBMassMonsterSpawnSubsystem* Subsystem = World->GetSubsystem<UBBMassMonsterSpawnSubsystem>();
		if (Subsystem && Subsystem->RegisterSpawner(*this, MonsterDefinitions, Area, FBBMassMonsterSpawnResult::CreateUObject(this, &ABBMassMonsterSpawnManager::HandleSpawnCompleted)))
			SpawnSubsystem = Subsystem;
	}

	Super::BeginPlay();
	if (SpawnSubsystem && !InitialSpawns.IsEmpty())
		RequestInitialSpawns();
}

// 플레이어가 준비되면 초기 목록을 한 번만 요청한다.
void ABBMassMonsterSpawnManager::RequestInitialSpawns()
{
	// 플레이어 생성이 늦어도 좌표를 지정한 외부 요청은 바로 접수할 수 있다.
	if (!IsValid(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		InitialSpawnTimer = GetWorldTimerManager().SetTimerForNextTick(this, &ABBMassMonsterSpawnManager::RequestInitialSpawns);
		return;
	}

	for (const FBBMassInitialSpawn& Entry : InitialSpawns)
	{
		if (Entry.SpawnCount <= 0) continue;
		if (RequestSpawnMonsters(Entry.StatsId, Entry.SpawnCount) == 0)
			KzLog::LogWarning(TEXT("Initial Mass monster spawn rejected. Manager=%s, StatsId=%d, Count=%d"), *GetName(), Entry.StatsId, Entry.SpawnCount);
	}
}

// 지정 위치에 한 마리를 요청하고 접수 실패 시 0을 반환한다.
int64 ABBMassMonsterSpawnManager::RequestSpawnMonster(int32 StatsId, const FTransform& SpawnTransform)
{
	return RequestSpawnMonsters(StatsId, 1, SpawnTransform);
}

// 같은 위치에 지정 수량을 한 번에 생성하도록 요청하고 접수 실패 시 0을 반환한다.
int64 ABBMassMonsterSpawnManager::RequestSpawnMonsters(int32 StatsId, int32 SpawnCount, const FTransform& SpawnTransform)
{
	if (!IsInGameThread() || !SpawnSubsystem) return 0;
	return SpawnSubsystem->RequestSpawnMonsters(*this, StatsId, SpawnCount, MakeArrayView(&SpawnTransform, 1));
}

// 위치 탐색은 Mass 작업이 끝난 뒤 실행하도록 수량만 큐에 넣는다.
int64 ABBMassMonsterSpawnManager::RequestSpawnMonsters(int32 StatsId, int32 SpawnCount)
{
	if (!IsInGameThread() || !SpawnSubsystem) return 0;
	return SpawnSubsystem->RequestSpawnMonsters(*this, StatsId, SpawnCount);
}

// 블루프린트의 주변 소환 노드도 C++ 수량 오버로드와 같은 요청을 사용한다.
int64 ABBMassMonsterSpawnManager::RequestSpawnMonstersNearPlayer(int32 StatsId, int32 SpawnCount)
{
	return RequestSpawnMonsters(StatsId, SpawnCount);
}

// 위치마다 한 마리씩 한 번에 생성하도록 요청하고 접수 실패 시 0을 반환한다.
int64 ABBMassMonsterSpawnManager::RequestSpawnMonstersAtTransforms(int32 StatsId, const TArray<FTransform>& SpawnTransforms)
{
	if (!IsInGameThread() || !SpawnSubsystem) return 0;
	return SpawnSubsystem->RequestSpawnMonsters(*this, StatsId, SpawnTransforms.Num(), SpawnTransforms);
}

// 이 매니저가 요청한 배치의 결과만 블루프린트로 전달한다.
void ABBMassMonsterSpawnManager::HandleSpawnCompleted(int64 RequestId, int32 StatsId, const TArray<FMassEntityHandle>& Handles)
{
	LastSpawnedCount = Handles.Num();
	OnSpawnCompleted.Broadcast(RequestId, StatsId, Handles);
}

// 이 매니저가 소환한 엔티티 중 현재도 유효한 핸들인지 확인한다.
bool ABBMassMonsterSpawnManager::IsSpawnedMonster(FMassEntityHandle Handle) const
{
	if (!IsInGameThread() || !SpawnSubsystem) return false;
	return SpawnSubsystem->IsSpawnedMonster(*this, Handle);
}

// 선분 또는 구형 범위에 닿은 몬스터를 표현 액터의 존재와 무관하게 찾는다.
bool ABBMassMonsterSpawnManager::FindMonstersInSweep(FVector Start, FVector End, float Radius, TArray<FMassEntityHandle>& Handles) const
{
	Handles.Reset();
	if (!IsInGameThread() || !SpawnSubsystem) return false;
	return SpawnSubsystem->FindMonstersInSweep(*this, Start, End, Radius, Handles);
}

// 매니저가 제거될 때 대기 요청을 취소하고 소유 엔티티만 정리한다.
void ABBMassMonsterSpawnManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 플레이어를 기다리던 초기 요청과 월드에 등록한 소환 처리를 함께 종료한다.
	GetWorldTimerManager().ClearTimer(InitialSpawnTimer);
	if (SpawnSubsystem)
		SpawnSubsystem->UnregisterSpawner(*this);
	SpawnSubsystem = nullptr;
	OnSpawnCompleted.Clear();
	LastSpawnedCount = 0;
	Super::EndPlay(EndPlayReason);
}
