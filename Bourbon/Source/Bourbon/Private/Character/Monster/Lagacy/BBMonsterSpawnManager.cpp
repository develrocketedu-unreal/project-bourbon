#include "Character/Monster/Lagacy/BBMonsterSpawnManager.h"

#include "BBProtoSubsystem.h"
#include "Bourbon/Generated/Proto/BBMonsterStatsProto.h"
#include "Character/Monster/Lagacy/BBBasicMonsterBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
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

// 같은 스탯의 초기 수량을 합산하고 플레이어가 준비되면 소환을 시작한다.
void ABBMonsterSpawnManager::BeginPlay()
{
	Super::BeginPlay();
	if (!CanSpawnMonsters()) return;

	// 같은 ID를 여러 번 입력해도 가중치는 한 번만 적용한다.
	for (const FBBMonsterSpawnPoint& Entry : InitialSpawns)
	{
		if (Entry.StatsId > 0 && Entry.SpawnCount > 0)
			RemainingCounts.FindOrAdd(Entry.StatsId) += Entry.SpawnCount;
	}
	SpawnInitialMonsters();
}

// 플레이 중인 서버 또는 싱글 플레이에서만 소환 요청을 허용한다.
bool ABBMonsterSpawnManager::CanSpawnMonsters() const
{
	if (!HasActorBegunPlay() && !IsActorBeginningPlay())
		return false;
	if (bIsClearingMonsters || IsActorBeingDestroyed())
		return false;
	if (!GetWorld() || !HasAuthority() || IsNetMode(NM_Client))
		return false;
	return true;
}

// 초기 수량이 남은 스탯 중에서 다음 소환 대상을 추첨한다.
void ABBMonsterSpawnManager::SpawnInitialMonsters()
{
	if (RemainingCounts.IsEmpty() || !CanSpawnMonsters())
		return;

	// 레벨의 BeginPlay 순서에 따라 플레이어가 늦게 생성되면 원점에 소환하지 않고 기다린다.
	if (!IsValid(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		GetWorldTimerManager().SetTimer(InitialSpawnTimer, this, &ABBMonsterSpawnManager::SpawnInitialMonsters, 0.1f);
		return;
	}

	// 많은 수량을 설정해도 한 프레임에 모든 액터 생성 비용이 몰리지 않게 한다.
	const int32 BatchSize = FMath::Max(1, InitialSpawnsPerFrame);
	for (int32 Index = 0; Index < BatchSize && !RemainingCounts.IsEmpty(); ++Index)
	{
		const int32 StatsId = ChooseStatsId(RemainingCounts);
		ABBBasicMonsterBase* Monster = SpawnMonsterNearPlayer(StatsId);

		// 배치 도중 이벤트로 매니저나 남은 요청이 정리될 수 있다.
		int64* Remaining = RemainingCounts.Find(StatsId);
		if (!Remaining || !CanSpawnMonsters()) return;
		if (!Monster)
		{
			// 잘못된 행이나 배치할 수 없는 종류가 다른 스탯의 소환까지 막지 않게 한다.
			KzLog::LogWarning(TEXT("Initial monster spawn failed. StatsId=%d, Remaining=%lld"), StatsId, *Remaining);
			RemainingCounts.Remove(StatsId);
			continue;
		}

		// 성공한 종류의 수량만 차감하고, 모두 소환한 종류는 다음 추첨에서 제외한다.
		if (--(*Remaining) == 0)
			RemainingCounts.Remove(StatsId);
	}

	if (!RemainingCounts.IsEmpty())
		InitialSpawnTimer = GetWorldTimerManager().SetTimerForNextTick(this, &ABBMonsterSpawnManager::SpawnInitialMonsters);
}

// 후보별 우선순위를 가중치로 사용하고 수량은 추첨 확률에 곱하지 않는다.
int32 ABBMonsterSpawnManager::ChooseStatsId(const TMap<int32, int64>& Candidates) const
{
	// 미지정 값이나 0 이하의 값도 최소 가중치 1을 부여해 남은 수량을 모두 뽑을 수 있게 한다.
	double TotalWeight = 0.0;
	for (const auto& Candidate : Candidates)
		TotalWeight += FMath::Max(1, SpawnPriorities.FindRef(Candidate.Key));

	double Draw = FMath::FRandRange(0.0, TotalWeight);
	for (const auto& Candidate : Candidates)
	{
		Draw -= FMath::Max(1, SpawnPriorities.FindRef(Candidate.Key));
		if (Draw <= 0.0) return Candidate.Key;
	}
	return INDEX_NONE;
}

// 초기 수량과 별개로 스탯별 가중치를 적용해 플레이어 주변에 한 마리를 소환한다.
ABBBasicMonsterBase* ABBMonsterSpawnManager::SpawnRandomMonster()
{
	if (!CanSpawnMonsters()) return nullptr;

	// 초기 설정과 우선순위 맵을 합쳐 같은 ID는 한 번만 추첨에 참여시킨다.
	TMap<int32, int64> Candidates;
	for (const FBBMonsterSpawnPoint& Entry : InitialSpawns)
	{
		if (Entry.StatsId > 0 && Entry.SpawnCount > 0)
			Candidates.Add(Entry.StatsId, 1);
	}
	for (const auto& Priority : SpawnPriorities)
	{
		if (Priority.Key > 0)
			Candidates.Add(Priority.Key, 1);
	}

	// 생성할 수 없는 종류는 이번 추첨에서 제외하고 다른 후보를 시도한다.
	const uint32 RequestGeneration = DespawnGeneration;
	while (!Candidates.IsEmpty() && RequestGeneration == DespawnGeneration && CanSpawnMonsters())
	{
		const int32 StatsId = ChooseStatsId(Candidates);
		if (ABBBasicMonsterBase* Monster = SpawnMonsterNearPlayer(StatsId))
			return Monster;
		Candidates.Remove(StatsId);
	}
	return nullptr;
}

// 지정한 스탯 행과 해당 종류에 연결된 몬스터 클래스를 함께 확인한다.
bool ABBMonsterSpawnManager::TryGetSpawnData(int32 StatsId, FBBMonsterStatsProto& OutStats, TSubclassOf<ABBBasicMonsterBase>& OutMonsterClass) const
{
	if (StatsId <= 0) return false;
	const UBBProtoSubsystem* ProtoSubsystem = GameInstanceUtility::GetSubsystem<UBBProtoSubsystem>(GetWorld());
	if (!ProtoSubsystem) return false;
	const FBBMonsterStatsProto* Stats = ProtoSubsystem->Get<FBBMonsterStatsProto>(StatsId);
	if (!Stats)
	{
		KzLog::LogWarning(TEXT("Monster stats not found. StatsId=%d"), StatsId);
		return false;
	}

	// 설정이 빠진 종류를 다른 몬스터로 대체하지 않도록 생성 전에 확인한다.
	const EBBMonsterType MonsterType = Stats->GetMonsterType();
	const TSubclassOf<ABBBasicMonsterBase> MonsterClass = MonsterClasses.FindRef(MonsterType);
	if (MonsterType == EBBMonsterType::None || !MonsterClass || MonsterClass->HasAnyClassFlags(CLASS_Abstract))
	{
		KzLog::LogWarning(TEXT("Invalid monster class. StatsId=%d, Type=%s"), StatsId, *UEnum::GetValueAsString(MonsterType));
		return false;
	}

	// 생성 이벤트에서 테이블을 다시 불러와도 요청한 값이 유지되도록 스탯을 복사한다.
	OutStats = *Stats;
	OutMonsterClass = MonsterClass;
	return true;
}

// 플레이어 주위 고리 안에서 몬스터 캡슐이 놓일 수 있는 위치를 찾는다.
bool ABBMonsterSpawnManager::TryFindSpawnTransform(const APawn& PlayerPawn, const ABBBasicMonsterBase& MonsterDefaults, FTransform& OutTransform) const
{
	const UCapsuleComponent* Capsule = Cast<UCapsuleComponent>(MonsterDefaults.GetRootComponent());
	if (!IsValid(Capsule)) return false;
	if (!FMath::IsFinite(MinSpawnRadius) || !FMath::IsFinite(MaxSpawnRadius) || MinSpawnRadius < 0.0f || MaxSpawnRadius < MinSpawnRadius)
		return false;
	if (!FMath::IsFinite(GroundSearchHeight) || GroundSearchHeight <= 0.0f)
		return false;
	if (!FMath::IsFinite(SpawnClearance) || SpawnClearance < 0.0f)
		return false;

	const FVector Center = PlayerPawn.GetActorLocation();
	const FVector VerticalOffset = FVector::UpVector * GroundSearchHeight;
	const FCollisionShape Shape = Capsule->GetCollisionShape();
	const FCollisionResponseParams Responses(Capsule->GetCollisionResponseToChannels());
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(MonsterSpawnGround), false, &PlayerPawn);

	// 반경의 제곱을 균등 추첨해 플레이어 가까운 쪽으로 밀도가 치우치지 않게 한다.
	const double Angle = FMath::FRandRange(0.0, UE_DOUBLE_TWO_PI);
	const FVector Direction(FMath::Cos(Angle), FMath::Sin(Angle), 0.0);
	const double Radius = FMath::Sqrt(FMath::FRandRange(FMath::Square(double(MinSpawnRadius)), FMath::Square(double(MaxSpawnRadius))));
	const FVector Candidate = Center + Direction * Radius;

	// 클래스의 실제 캡슐로 바닥을 찾고 관통한 위치나 벽에 걸친 위치는 버린다.
	FHitResult Hit;
	if (!GetWorld()->SweepSingleByChannel(Hit, Candidate + VerticalOffset, Candidate - VerticalOffset, FQuat::Identity, Capsule->GetCollisionObjectType(), Shape, Query, Responses))
		return false;
	if (!Hit.IsValidBlockingHit() || Hit.ImpactNormal.Z < 0.7)
		return false;

	// 스윕 결과는 이미 캡슐 중심이므로 바닥과 접촉하지 않을 만큼만 띄운다.
	const FVector Location = Hit.Location + FVector::UpVector * SpawnClearance;
	if (GetWorld()->OverlapBlockingTestByChannel(Location, FQuat::Identity, Capsule->GetCollisionObjectType(), Shape, Query, Responses))
		return false;
	OutTransform = FTransform((-Direction).Rotation(), Location);
	return true;
}

// 지정한 스탯의 몬스터를 플레이어 주변의 유효한 바닥에 소환한다.
ABBBasicMonsterBase* ABBMonsterSpawnManager::SpawnMonsterNearPlayer(int32 StatsId)
{
	if (!CanSpawnMonsters()) return nullptr;
	const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!IsValid(PlayerPawn)) return nullptr;

	FBBMonsterStatsProto Stats;
	TSubclassOf<ABBBasicMonsterBase> MonsterClass;
	if (!TryGetSpawnData(StatsId, Stats, MonsterClass))
		return nullptr;

	// 바닥 검사 후 실제 생성에서 충돌하는 경우도 같은 스탯으로 새로운 위치를 시도한다.
	const int32 Attempts = FMath::Clamp(MaxSpawnAttempts, 1, 64);
	const uint32 RequestGeneration = DespawnGeneration;
	for (int32 Attempt = 0; Attempt < Attempts; ++Attempt)
	{
		FTransform SpawnTransform;
		if (!TryFindSpawnTransform(*PlayerPawn, *MonsterClass.GetDefaultObject(), SpawnTransform))
			continue;
		if (ABBBasicMonsterBase* Monster = AcquireMonster(MonsterClass, Stats, SpawnTransform, ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding))
			return Monster;
		if (!CanSpawnMonsters() || !IsValid(PlayerPawn) || RequestGeneration != DespawnGeneration)
			return nullptr;
	}
	KzLog::LogWarning(TEXT("Monster spawn attempts exhausted. StatsId=%d, Radius=%.0f..%.0f"), StatsId, MinSpawnRadius, MaxSpawnRadius);
	return nullptr;
}

// 스탯 ID에 맞는 몬스터를 월드 좌표에 소환하고 실패하면 nullptr을 반환한다.
ABBBasicMonsterBase* ABBMonsterSpawnManager::SpawnMonster(int32 StatsId, const FTransform& SpawnTransform)
{
	if (!CanSpawnMonsters() || !SpawnTransform.IsValid())
		return nullptr;

	FBBMonsterStatsProto Stats;
	TSubclassOf<ABBBasicMonsterBase> MonsterClass;
	if (!TryGetSpawnData(StatsId, Stats, MonsterClass))
		return nullptr;

	// 좌표를 직접 지정해도 대기 개체가 벽 속에서 활성화되지 않도록 캡슐 공간을 확인한다.
	if (PooledMonsters.Contains(MonsterClass.Get()))
	{
		const UCapsuleComponent* Capsule = Cast<UCapsuleComponent>(MonsterClass.GetDefaultObject()->GetRootComponent());
		if (!IsValid(Capsule)) return nullptr;
		const FTransform RootTransform = Capsule->GetRelativeTransform() * SpawnTransform;
		const FVector Scale = RootTransform.GetScale3D().GetAbs();
		const FCollisionShape Shape = FCollisionShape::MakeCapsule(Capsule->GetUnscaledCapsuleRadius() * FMath::Min(Scale.X, Scale.Y), Capsule->GetUnscaledCapsuleHalfHeight() * Scale.Z);
		if (GetWorld()->OverlapBlockingTestByChannel(RootTransform.GetLocation(), RootTransform.GetRotation(), Capsule->GetCollisionObjectType(), Shape, FCollisionQueryParams::DefaultQueryParam, FCollisionResponseParams(Capsule->GetCollisionResponseToChannels())))
			return nullptr;
	}
	return AcquireMonster(MonsterClass, Stats, SpawnTransform, ESpawnActorCollisionHandlingMethod::Undefined);
}

// 같은 클래스의 대기 개체를 먼저 꺼내고 없을 때만 지연 생성한다.
ABBBasicMonsterBase* ABBMonsterSpawnManager::AcquireMonster(TSubclassOf<ABBBasicMonsterBase> MonsterClass, const FBBMonsterStatsProto& Stats, const FTransform& SpawnTransform, ESpawnActorCollisionHandlingMethod CollisionHandling)
{
	// 풀에서 먼저 분리해 재활성화 이벤트가 같은 개체를 다시 대여하지 못하게 한다.
	const uint32 RequestGeneration = DespawnGeneration;
	ABBBasicMonsterBase* Monster = nullptr;
	const TObjectKey<UClass> ClassKey(MonsterClass.Get());
	while (auto* Found = PooledMonsters.Find(ClassKey))
	{
		const TObjectKey<ABBBasicMonsterBase> MonsterKey = *Found;
		PooledMonsters.RemoveSingle(ClassKey, MonsterKey);
		Monster = MonsterKey.ResolveObjectPtr();
		if (IsValid(Monster) && !Monster->IsActorBeingDestroyed())
			break;
		Monster = nullptr;
	}

	// 복구할 수 없는 개체가 같은 클래스의 다음 요청을 계속 막지 않도록 폐기한다.
	if (Monster && !Monster->TryLeavePool(Stats, SpawnTransform))
	{
		if (IsValid(Monster))
			Monster->Destroy();
		if (!CanSpawnMonsters() || RequestGeneration != DespawnGeneration)
			return nullptr;
		Monster = nullptr;
	}
	if (!Monster)
	{
		// 새 개체에는 BeginPlay 전에 스탯을 적용하고, 랜덤 위치는 충돌로 반경 밖에 밀리지 않게 한다.
		Monster = GetWorld()->SpawnActorDeferred<ABBBasicMonsterBase>(MonsterClass, SpawnTransform, this, nullptr, CollisionHandling);
		if (!IsValid(Monster)) return nullptr;
		if (!Monster->TryApplySpawnData(Stats))
		{
			KzLog::LogWarning(TEXT("Failed to apply monster stats. StatsId=%d"), Stats.GetId());
			Monster->Destroy();
			return nullptr;
		}
		Monster->FinishSpawning(SpawnTransform);
	}

	// 생성 또는 재활성화 이벤트에서 액터나 매니저가 제거됐는지 확인한다.
	if (!IsValid(Monster) || Monster->IsActorBeingDestroyed())
		return nullptr;
	if (!IsValid(this) || !CanSpawnMonsters())
	{
		Monster->Destroy();
		return nullptr;
	}

	TrackMonster(Monster);
	// 소환 중 일괄 회수가 실행됐다면 방금 등록한 개체도 즉시 회수한다.
	if (RequestGeneration != DespawnGeneration)
	{
		DespawnMonster(Monster);
		return nullptr;
	}
	return Monster;
}

// 관리 목록과 종료 이벤트에 같은 개체를 등록한다.
void ABBMonsterSpawnManager::TrackMonster(ABBBasicMonsterBase* Monster)
{
	// 풀에 있는 동안에도 외부 파괴를 추적하므로 중복 연결만 방지한다.
	SpawnedMonsters.Add(Monster);
	Monster->OnEndPlay.AddUniqueDynamic(this, &ABBMonsterSpawnManager::OnMonsterEndPlay);
}

// 이 매니저가 소환한 몬스터 한 마리를 회수한다.
bool ABBMonsterSpawnManager::DespawnMonster(ABBBasicMonsterBase* Monster)
{
	// 직접 배치된 개체, 다른 매니저의 개체와 이미 회수된 개체를 제외한다.
	if (!IsValid(Monster) || Monster->IsActorBeingDestroyed())
		return false;
	if (!SpawnedMonsters.Remove(Monster)) return false;

	// 충돌 종료 이벤트에서 같은 개체의 반환을 요청하더라도 한 번만 처리한다.
	if (!ReleaseMonster(Monster))
	{
		if (IsValid(Monster) && IsValid(this) && !IsActorBeingDestroyed())
			TrackMonster(Monster);
		return false;
	}
	return true;
}

// 전투에서 빠진 몬스터를 다음 소환을 위해 클래스별로 보관한다.
bool ABBMonsterSpawnManager::ReleaseMonster(ABBBasicMonsterBase* Monster)
{
	const bool bEnteredPool = Monster->TryEnterPool();
	if (!IsValid(Monster)) return false;

	// 필수 컴포넌트가 없거나 비활성화 이벤트로 매니저가 종료된 경우에는 개체를 폐기한다.
	if (!bEnteredPool || !IsValid(this) || IsActorBeingDestroyed() || (!HasActorBegunPlay() && !IsActorBeginningPlay()))
	{
		if (!Monster->Destroy()) return false;
	}
	else
		PooledMonsters.Add(Monster->GetClass(), Monster);
	return true;
}

// 다음 전투에 이전 개체가 남지 않도록 관리 중인 몬스터를 모두 회수한다.
void ABBMonsterSpawnManager::DespawnAllMonsters()
{
	if (bIsClearingMonsters) return;

	// 대기 중이던 초기 소환이 회수 직후에 실행되지 않도록 함께 취소한다.
	TGuardValue<bool> ClearingGuard(bIsClearingMonsters, true);
	++DespawnGeneration;
	GetWorldTimerManager().ClearTimer(InitialSpawnTimer);
	RemainingCounts.Reset();

	// 회수 이벤트가 다른 개체를 제거해도 순회가 깨지지 않도록 목록을 복사한다.
	for (ABBBasicMonsterBase* Monster : SpawnedMonsters.Array())
		DespawnMonster(Monster);
}

// 외부에서 제거되거나 레벨을 떠난 몬스터도 관리 목록에서 제외한다.
void ABBMonsterSpawnManager::OnMonsterEndPlay(AActor* EndedActor, EEndPlayReason::Type EndPlayReason)
{
	// 활성과 대기 중 어느 상태에서 파괴되더라도 다시 대여하지 않는다.
	ABBBasicMonsterBase* Monster = CastChecked<ABBBasicMonsterBase>(EndedActor);
	Monster->OnEndPlay.RemoveDynamic(this, &ABBMonsterSpawnManager::OnMonsterEndPlay);
	SpawnedMonsters.Remove(Monster);
	PooledMonsters.RemoveSingle(Monster->GetClass(), Monster);
}

// 매니저가 제거될 때 소환한 몬스터와 종료 이벤트 연결을 정리한다.
void ABBMonsterSpawnManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	TGuardValue<bool> ClearingGuard(bIsClearingMonsters, true);
	GetWorldTimerManager().ClearTimer(InitialSpawnTimer);
	RemainingCounts.Reset();

	// 파괴 이벤트에서 목록이 바뀌지 않게 활성 개체와 대기 개체를 먼저 분리한다.
	TSet<TObjectPtr<ABBBasicMonsterBase>> OwnedMonsters = MoveTemp(SpawnedMonsters);
	for (const auto& Pair : PooledMonsters)
	{
		if (ABBBasicMonsterBase* Monster = Pair.Value.ResolveObjectPtr())
			OwnedMonsters.Add(Monster);
	}
	PooledMonsters.Reset();

	// 월드 자체가 끝나는 경우는 엔진에 정리를 맡기고 매니저만 사라질 때는 직접 파괴한다.
	for (ABBBasicMonsterBase* Monster : OwnedMonsters)
	{
		if (!IsValid(Monster)) continue;
		Monster->OnEndPlay.RemoveDynamic(this, &ABBMonsterSpawnManager::OnMonsterEndPlay);
		if (EndPlayReason == EEndPlayReason::Destroyed || EndPlayReason == EEndPlayReason::RemovedFromWorld)
			Monster->Destroy();
	}
	Super::EndPlay(EndPlayReason);
}
