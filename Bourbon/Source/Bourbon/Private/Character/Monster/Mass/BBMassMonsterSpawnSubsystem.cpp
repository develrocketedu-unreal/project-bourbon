#include "Character/Monster/Mass/BBMassMonsterSpawnSubsystem.h"

#include "BBMassMonsterBody.h"
#include "BBProtoSubsystem.h"
#include "Bourbon/Generated/Proto/BBMonsterStatsProto.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Mass/EntityFragments.h"
#include "MassActorSpawnerSubsystem.h"
#include "MassCommandBuffer.h"
#include "MassEntityConfigAsset.h"
#include "MassEntityManager.h"
#include "MassEntityTemplate.h"
#include "MassSpawnerSubsystem.h"
#include "Utilities/GameInstanceUtility.h"
#include "Utilities/KzLog.h"

// 반경과 탐색 높이가 올바를 때만 주변 소환을 허용한다.
bool FBBMassMonsterSpawnArea::IsValid() const
{
	if (!FMath::IsFinite(MinSpawnRadius) || !FMath::IsFinite(MaxSpawnRadius) || MinSpawnRadius < 0.0f || MaxSpawnRadius < MinSpawnRadius)
		return false;
	if (!FMath::IsFinite(GroundSearchHeight) || GroundSearchHeight <= 0.0f)
		return false;
	if (!FMath::IsFinite(SpawnClearance) || SpawnClearance < 0.0f)
		return false;
	return true;
}

namespace
{
	// 전투와 이동에 사용할 수 없는 행은 캐시에 넣기 전에 걸러낸다.
	bool IsValidMonsterStats(const FBBMonsterStatsProto& Stats)
	{
		if (Stats.GetId() <= 0 || Stats.GetDropExperience() < 0) return false;
		if (!FMath::IsFinite(Stats.GetMaxHealth()) || Stats.GetMaxHealth() < 1.0f)
			return false;

		// 추적이나 돌진을 끄기 위한 0은 허용한다.
		for (const float Value : {Stats.GetAttackPower(), Stats.GetMoveSpeed(), Stats.GetStopDistance(), Stats.GetChargeSpeed(), Stats.GetChargeDistance()})
		{
			if (!FMath::IsFinite(Value) || Value < 0.0f) return false;
		}
		return true;
	}

	// 표현 액터를 생성하지 않고 기본 캡슐의 크기와 충돌 응답을 읽는다.
	bool CacheMonsterCapsule(FBBMassCachedMonsterDefinition& Cached)
	{
		UClass* LoadedClass = Cached.Source.BodyClass.LoadSynchronous();
		if (!IsValid(LoadedClass) || LoadedClass->HasAnyClassFlags(CLASS_Abstract) || !LoadedClass->IsChildOf(ABBMassMonsterBody::StaticClass()))
			return false;

		Cached.BodyClass = LoadedClass;
		const ABBMassMonsterBody* BodyDefaults = Cached.BodyClass.GetDefaultObject();
		if (!IsValid(BodyDefaults)) return false;
		const UCapsuleComponent* Capsule = Cast<UCapsuleComponent>(BodyDefaults->GetRootComponent());
		if (!IsValid(Capsule)) return false;

		float Radius = 0.0f;
		float HalfHeight = 0.0f;
		Capsule->GetUnscaledCapsuleSize(Radius, HalfHeight);

		// 캡슐 크기 검증
		if (!FMath::IsFinite(Radius) || !FMath::IsFinite(HalfHeight)) return false;
		if (Radius <= 0.0f || HalfHeight < Radius) return false;
		Cached.CapsuleRadius = Radius;
		Cached.CapsuleHalfHeight = HalfHeight;
		Cached.Channel = Capsule->GetCollisionObjectType();
		Cached.Responses = Capsule->GetCollisionResponseToChannels();
		return true;
	}

	// 한 요청 안에서는 반경 계산과 충돌 검사 조건을 모든 후보가 공유한다.
	struct FBBMassMonsterSpawnQuery
	{
		double MinRadiusSquared;
		double MaxRadiusSquared;
		FVector VerticalOffset;
		float Clearance;
		FCollisionShape Shape;
		ECollisionChannel Channel;
		FCollisionResponseParams Responses;

		// 플레이어 주변 고리 안의 후보 하나를 추첨해 바닥과 장애물을 검사한다.
		bool TryFindSpawnTransform(const UWorld& World, const FVector& Center, const FCollisionQueryParams& Query, FTransform& OutTransform) const
		{
			// 반경의 제곱을 균등 추첨하면 고리 안쪽과 바깥쪽의 단위 면적당 밀도가 같다.
			const double Angle = FMath::FRandRange(0.0, UE_DOUBLE_TWO_PI);
			const FVector Direction(FMath::Cos(Angle), FMath::Sin(Angle), 0.0);
			const double Radius = FMath::Sqrt(FMath::FRandRange(MinRadiusSquared, MaxRadiusSquared));
			const FVector Candidate = Center + Direction * Radius;

			// 스윕 시작부터 겹친 위치와 벽에 가까운 급경사를 제외한다.
			FHitResult Hit;
			if (!World.SweepSingleByChannel(Hit, Candidate + VerticalOffset, Candidate - VerticalOffset, FQuat::Identity, Channel, Shape, Query, Responses))
				return false;
			if (!Hit.IsValidBlockingHit() || Hit.ImpactNormal.Z < 0.7)
				return false;

			// 스윕 결과는 캡슐 중심이므로 여유 높이만 더하고 플레이어를 바라보게 한다.
			const FVector Location = Hit.Location + FVector::UpVector * Clearance;
			if (World.OverlapBlockingTestByChannel(Location, FQuat::Identity, Channel, Shape, Query, Responses))
				return false;
			OutTransform = FTransform((-Direction).Rotation(), Location);
			return true;
		}
	};
}

// 게임 월드에서만 소환 처리를 준비한다.
bool UBBMassMonsterSpawnSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer)) return false;
	const UWorld* World = Cast<UWorld>(Outer);
	if (!World || !World->IsGameWorld()) return false;
	return true;
}

// 엔진 Mass 서브시스템을 연결하고 월드에 한 번만 처리 콜백을 등록한다.
void UBBMassMonsterSpawnSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// 엔진 스포너 초기화가 끝난 뒤 같은 월드의 엔티티 매니저를 사용한다.
	MassSpawner = Collection.InitializeDependency<UMassSpawnerSubsystem>();
	if (!MassSpawner)
	{
		KzLog::LogWarning(TEXT("Mass monster spawning unavailable: missing MassSpawnerSubsystem."));
		return;
	}

	EntityManager = MassSpawner->GetEntityManagerChecked().AsShared();
	ActorSpawner = Collection.InitializeDependency<UMassActorSpawnerSubsystem>();
	if (!ActorSpawner)
		KzLog::LogWarning(TEXT("Missing MassActorSpawnerSubsystem for monster bodies."));
	FWorldDelegates::OnWorldPostActorTick.AddUObject(this, &UBBMassMonsterSpawnSubsystem::ProcessSpawnQueue);
}

// 월드가 종료되면 대기 요청과 에셋 참조를 해제한다.
void UBBMassMonsterSpawnSubsystem::Deinitialize()
{
	// 월드 종료 시 엔티티 저장소는 Mass가 정리한다.
	FWorldDelegates::OnWorldPostActorTick.RemoveAll(this);
	PendingRequests.Reset();
	Spawners.Reset();
	MonstersByStatsId.Reset();
	CachedDefinitions.Reset();
	EntityManager.Reset();
	ActorSpawner = nullptr;
	MassSpawner = nullptr;
	Super::Deinitialize();
}

// 첫 등록 시 전투와 이동에 사용할 스탯 행을 월드 캐시에 복사한다.
void UBBMassMonsterSpawnSubsystem::CacheMonsterStats()
{
	UBBProtoSubsystem* ProtoSubsystem = GameInstanceUtility::GetSubsystem<UBBProtoSubsystem>(GetWorld());
	if (!ProtoSubsystem || !ProtoSubsystem->TryLoad())
	{
		KzLog::LogWarning(TEXT("Mass monster spawning unavailable: failed to load Proto tables."));
		return;
	}

	// 나중에 다른 종류가 등록되더라도 Proto를 다시 순회하지 않도록 유효한 행을 저장한다.
	for (const FBBMonsterStatsProto* Stats : ProtoSubsystem->GetAll<FBBMonsterStatsProto>())
	{
		if (!Stats || Stats->GetMonsterType() == EBBMonsterType::None) continue;
		if (!IsValidMonsterStats(*Stats))
		{
			KzLog::LogWarning(TEXT("Invalid Mass monster stats. StatsId=%d"), Stats->GetId());
			continue;
		}

		FBBMassCachedMonster& Cached = MonstersByStatsId.Add(Stats->GetId());
		Cached.Type = Stats->GetMonsterType();
		Cached.Monster.StatsId = Stats->GetId();
		Cached.Monster.MaxHealth = Stats->GetMaxHealth();
		Cached.Monster.CurrentHealth = Cached.Monster.MaxHealth;
		Cached.Monster.AttackPower = Stats->GetAttackPower();
		Cached.Monster.DropExperience = Stats->GetDropExperience();
		Cached.Move.MoveSpeed = Stats->GetMoveSpeed();
		Cached.Move.StopDistance = Stats->GetStopDistance();
		Cached.Move.ChargeSpeed = Stats->GetChargeSpeed();
		Cached.Move.ChargeDistance = Stats->GetChargeDistance();
	}

	if (MonstersByStatsId.IsEmpty())
		KzLog::LogWarning(TEXT("No valid Mass monster stats in Proto tables."));
}

// 에셋 조합별로 템플릿과 표현 클래스의 캡슐을 한 번만 준비한다.
int32 UBBMassMonsterSpawnSubsystem::FindOrCacheDefinition(const FBBMassMonsterDefinition& Definition)
{
	// 같은 종류에도 매니저마다 다른 설정이 지정될 수 있어 두 경로를 함께 비교한다.
	const int32 ExistingIndex = CachedDefinitions.IndexOfByPredicate([&Definition](const FBBMassCachedMonsterDefinition& Cached)
	{
		return Cached.Source.EntityConfig == Definition.EntityConfig && Cached.Source.BodyClass == Definition.BodyClass;
	});
	if (ExistingIndex != INDEX_NONE) return ExistingIndex;

	UMassEntityConfigAsset* Config = Definition.EntityConfig.LoadSynchronous();
	if (!IsValid(Config))
	{
		KzLog::LogWarning(TEXT("Missing Mass monster config. Config=%s"), *Definition.EntityConfig.ToString());
		return INDEX_NONE;
	}

	// 생성 직후 초기화할 세 프래그먼트가 모두 있어야 등록한다.
	const FMassEntityTemplate& EntityTemplate = Config->GetOrCreateEntityTemplate(*GetWorld());
	const FMassEntityTemplateData& Data = EntityTemplate.GetTemplateData();
	if (!EntityTemplate.IsValid() || !Data.HasFragment<FTransformFragment>() || !Data.HasFragment<FBBMassMonsterFragment>() || !Data.HasFragment<FBBMassMonsterMoveFragment>())
	{
		KzLog::LogWarning(TEXT("Invalid Mass monster template. Config=%s"), *Config->GetPathName());
		return INDEX_NONE;
	}

	// Body를 생략한 직접 좌표 소환과 지정한 클래스의 로드 실패를 구분한다.
	FBBMassCachedMonsterDefinition Cached;
	Cached.Source = Definition;
	Cached.EntityConfig = Config;
	Cached.EntityTemplate = EntityTemplate.AsShared();
	if (!Definition.BodyClass.IsNull() && !CacheMonsterCapsule(Cached))
	{
		KzLog::LogWarning(TEXT("Invalid Mass monster body or capsule. BodyClass=%s"), *Definition.BodyClass.ToString());
		if (!Cached.BodyClass) return INDEX_NONE;
	}
	return CachedDefinitions.Add(MoveTemp(Cached));
}

// 요청자의 소환 설정을 등록하고 같은 에셋 조합은 기존 캐시를 재사용한다.
bool UBBMassMonsterSpawnSubsystem::RegisterSpawner(AActor& Requester, const TMap<EBBMonsterType, FBBMassMonsterDefinition>& Definitions, const FBBMassMonsterSpawnArea& Area, FBBMassMonsterSpawnResult OnCompleted)
{
	if (!IsInGameThread() || !EntityManager) return false;
	const UWorld* World = GetWorld();
	if (!World || World->bIsTearingDown || World->IsNetMode(NM_Client))
		return false;
	if (Requester.GetWorld() != World || !Requester.HasAuthority() || Requester.IsActorBeingDestroyed() || Spawners.Contains(&Requester))
		return false;

	// 에셋과 Proto는 실제 소환 요청자가 있는 월드에서만 준비한다.
	if (MonstersByStatsId.IsEmpty())
		CacheMonsterStats();
	if (MonstersByStatsId.IsEmpty()) return false;

	FBBMassSpawner Spawner;
	for (const auto& Pair : Definitions)
	{
		if (Pair.Key == EBBMonsterType::None) continue;
		const int32 DefinitionIndex = FindOrCacheDefinition(Pair.Value);
		if (DefinitionIndex != INDEX_NONE)
			Spawner.DefinitionIndices.Add(Pair.Key, DefinitionIndex);
	}
	if (Spawner.DefinitionIndices.IsEmpty()) return false;

	// 월드 공통 캐시와 별개로 요청자별 소환 영역과 완료 처리만 연결한다.
	if (!Area.IsValid())
		KzLog::LogWarning(TEXT("Invalid Mass monster spawn area. Requester=%s"), *Requester.GetName());
	Spawner.Area = Area;
	Spawner.OnCompleted = MoveTemp(OnCompleted);
	Spawners.Add(&Requester, MoveTemp(Spawner));
	return true;
}

// 요청자가 종료될 때 해당 요청과 소환한 엔티티 및 표현 액터를 정리한다.
void UBBMassMonsterSpawnSubsystem::UnregisterSpawner(AActor& Requester)
{
	const TObjectKey<AActor> Key(&Requester);

	// 회수 중 콜백이 발생해도 같은 몬스터를 다시 회수하지 않도록 등록부터 해제한다.
	FBBMassSpawner RemovedSpawner;
	if (!Spawners.RemoveAndCopyValue(Key, RemovedSpawner)) return;

	// 같은 액터가 다시 등록되어도 이전 요청을 실행하지 않도록 대기열의 연결을 끊는다.
	for (FBBMassMonsterSpawnRequest& Request : PendingRequests)
	{
		if (Request.Requester == Key)
			Request.Requester = TObjectKey<AActor>();
	}

	// 월드 전체가 종료되는 경우에는 엔진이 액터와 엔티티 저장소를 함께 정리한다.
	const UWorld* World = GetWorld();
	if (!World || World->bIsTearingDown) return;

	// Mass 처리 중에도 구조 변경은 명령 버퍼를 통해 일괄 예약한다.
	if (EntityManager && !RemovedSpawner.SpawnedMonsters.IsEmpty())
		EntityManager->Defer().DestroyEntities(RemovedSpawner.SpawnedMonsters.Array());
	for (const auto& Pair : RemovedSpawner.BodyByEntity)
		ReleaseBody(Pair.Value.Get());
}

// 검증된 요청만 월드 대기열에 저장하고 처리 중에도 요청 번호를 발급한다.
int64 UBBMassMonsterSpawnSubsystem::RequestSpawnMonsters(AActor& Requester, int32 StatsId, int32 SpawnCount, TConstArrayView<FTransform> SpawnTransforms)
{
	// 엔티티 구조 변경은 나중에 처리하고 대기열 접근은 게임 스레드로 제한한다.
	if (!IsInGameThread() || SpawnCount <= 0) return 0;
	if (!Requester.HasAuthority() || Requester.IsActorBeingDestroyed())
		return 0;
	const UWorld* World = GetWorld();
	if (!World || World->bIsTearingDown || World->IsNetMode(NM_Client) || Requester.GetWorld() != World)
		return 0;

	const FBBMassSpawner* Spawner = Spawners.Find(&Requester);
	const FBBMassCachedMonster* Cached = MonstersByStatsId.Find(StatsId);
	if (!Spawner || !Cached) return 0;
	const int32* DefinitionIndex = Spawner->DefinitionIndices.Find(Cached->Type);
	if (!DefinitionIndex) return 0;
	const FBBMassCachedMonsterDefinition& Definition = CachedDefinitions[*DefinitionIndex];
	if (Definition.BodyClass && !IsValid(ActorSpawner)) return 0;

	// 주변 소환에만 영역과 캡슐이 필요하고, 지정 좌표는 한 개 또는 수량만큼만 허용한다.
	if (SpawnTransforms.IsEmpty())
	{
		if (!Spawner->Area.IsValid() || Definition.CapsuleRadius <= 0.0f)
			return 0;
	}
	else if (SpawnTransforms.Num() != 1 && SpawnTransforms.Num() != SpawnCount)
		return 0;
	for (const FTransform& Transform : SpawnTransforms)
	{
		if (!Transform.IsValid()) return 0;
	}

	// 요청자와 스탯은 키로 참조하고 호출자의 좌표 배열만 복사한다.
	FBBMassMonsterSpawnRequest& Request = PendingRequests.EmplaceLast();
	Request.Requester = &Requester;
	Request.RequestId = ++LastRequestId;
	Request.StatsId = StatsId;
	Request.SpawnCount = SpawnCount;
	if (!SpawnTransforms.IsEmpty())
		Request.Transforms.Append(SpawnTransforms.GetData(), SpawnTransforms.Num());
	return Request.RequestId;
}

// 현재 월드의 Mass 작업이 끝났을 때 기존 대기 요청만 순서대로 꺼낸다.
void UBBMassMonsterSpawnSubsystem::ProcessSpawnQueue(UWorld* TickedWorld, ELevelTick TickType, float DeltaSeconds)
{
	if (TickedWorld != GetWorld() || bProcessingQueue || TickedWorld->bIsTearingDown || PendingRequests.IsEmpty())
		return;

	// 완료 이벤트에서 추가한 요청은 다음 처리 시점에 실행해 재진입과 무한 소환을 막는다.
	TGuardValue<bool> ProcessingGuard(bProcessingQueue, true);
	const int32 RequestCount = PendingRequests.Num();
	for (int32 Index = 0; Index < RequestCount; ++Index)
	{
		// Mass 처리 중이면 아직 꺼내지 않은 요청을 다음 기회까지 유지한다.
		if (!EntityManager || EntityManager->IsProcessing() || TickedWorld->bIsTearingDown)
			return;

		FBBMassMonsterSpawnRequest Request;
		if (!PendingRequests.TryPopFirst(Request)) return;
		const AActor* Requester = Request.Requester.ResolveObjectPtr();
		if (!Requester || Requester->IsActorBeingDestroyed() || !Requester->HasAuthority())
			continue;
		SpawnBatch(Request);
	}
}

// 요청자의 영역과 몬스터 캡슐을 사용해 플레이어 주변의 소환 위치를 찾는다.
void UBBMassMonsterSpawnSubsystem::FindSpawnTransforms(const FBBMassMonsterSpawnArea& Area, const FBBMassCachedMonsterDefinition& Definition, FBBMassMonsterSpawnRequest& Request) const
{
	UWorld& World = GetWorldRef();
	const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(&World, 0);
	if (!IsValid(PlayerPawn))
	{
		// 플레이어가 없으면 월드 원점에 생성하지 않고 빈 결과로 요청을 마친다.
		KzLog::LogWarning(TEXT("Mass monster spawn skipped: no player pawn. RequestId=%lld"), Request.RequestId);
		return;
	}

	// 종류별 캡슐과 요청자의 반경을 배치당 한 번만 조합한다.
	const FBBMassMonsterSpawnQuery Search{
		FMath::Square(double(Area.MinSpawnRadius)),
		FMath::Square(double(Area.MaxSpawnRadius)),
		FVector::UpVector * Area.GroundSearchHeight,
		Area.SpawnClearance,
		FCollisionShape::MakeCapsule(Definition.CapsuleRadius, Definition.CapsuleHalfHeight),
		Definition.Channel,
		FCollisionResponseParams(Definition.Responses)
	};
	const int32 Attempts = FMath::Clamp(Area.MaxSpawnAttempts, 1, 64);
	const FVector Center = PlayerPawn->GetActorLocation();
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(MassMonsterSpawnGround), false, PlayerPawn);
	Request.Transforms.Reserve(Request.SpawnCount);
	for (int32 Index = 0; Index < Request.SpawnCount; ++Index)
	{
		// 한 마리의 시도 횟수가 소진되어도 다른 몬스터의 위치는 계속 찾는다.
		for (int32 Attempt = 0; Attempt < Attempts; ++Attempt)
		{
			FTransform SpawnTransform;
			if (!Search.TryFindSpawnTransform(World, Center, Query, SpawnTransform))
				continue;
			Request.Transforms.Add(SpawnTransform);
			break;
		}
	}

	if (Request.Transforms.Num() < Request.SpawnCount)
		KzLog::LogWarning(TEXT("Mass monster spawn positions unavailable. RequestId=%lld, StatsId=%d, Found=%d, Requested=%d"), Request.RequestId, Request.StatsId, Request.Transforms.Num(), Request.SpawnCount);
}

// 엔티티를 일괄 생성하고 필요한 표현 액터까지 연결된 결과를 통지한다.
void UBBMassMonsterSpawnSubsystem::SpawnBatch(FBBMassMonsterSpawnRequest& Request)
{
	FBBMassSpawner* Spawner = Spawners.Find(Request.Requester);
	if (!Spawner) return;

	// 캐시는 월드가 끝날 때까지 유지하고 요청자는 등록 시 확정한 설정을 사용한다.
	const FBBMassCachedMonster& Cached = MonstersByStatsId.FindChecked(Request.StatsId);
	const FBBMassCachedMonsterDefinition& Definition = CachedDefinitions[Spawner->DefinitionIndices.FindChecked(Cached.Type)];
	// 액터 생성 중 캐시 배열이 변경되어도 사용할 수 있도록 클래스를 복사한다.
	const TSubclassOf<ABBMassMonsterBody> BodyClass = Definition.BodyClass;
	if (Request.Transforms.IsEmpty())
	{
		FindSpawnTransforms(Spawner->Area, Definition, Request);
		Request.SpawnCount = Request.Transforms.Num();
	}

	TArray<FMassEntityHandle> Handles;
	if (Request.SpawnCount > 0)
	{
		// 생성 컨텍스트의 마지막 참조를 초기화 완료 시점까지 유지한다.
		auto Creation = MassSpawner->SpawnEntities(*Definition.EntityTemplate, Request.SpawnCount, Handles);
		for (int32 Index = 0; Index < Handles.Num(); ++Index)
		{
			const FMassEntityHandle Handle = Handles[Index];
			const FTransform& Transform = Request.Transforms[Request.Transforms.Num() == 1 ? 0 : Index];
			EntityManager->GetFragmentDataChecked<FTransformFragment>(Handle).SetTransform(Transform);
			EntityManager->GetFragmentDataChecked<FBBMassMonsterFragment>(Handle) = Cached.Monster;
			EntityManager->GetFragmentDataChecked<FBBMassMonsterMoveFragment>(Handle) = Cached.Move;
		}

		// 생성 옵저버에서 요청자가 종료되어도 이번 배치까지 회수되도록 먼저 등록한다.
		Spawner = Spawners.Find(Request.Requester);
		if (!Spawner)
		{
			EntityManager->Defer().DestroyEntities(Handles);
			return;
		}
		Spawner->SpawnedMonsters.Append(Handles);
		Creation.Reset();

		// Body를 설정하지 않은 직접 좌표 요청은 엔티티만 생성한다.
		if (BodyClass)
			ConnectBodies(Request.Requester, Handles, BodyClass);
	}

	// 뒤에 생성한 액터의 BeginPlay나 오버랩에서 앞선 몬스터가 제거될 수 있다.
	Spawner = FindActiveSpawner(Request.Requester);
	if (!Spawner) return;
	Handles.RemoveAll([this, Spawner, bNeedsBody = BodyClass != nullptr](FMassEntityHandle Handle)
	{
		if (!Spawner->SpawnedMonsters.Contains(Handle)) return true;
		const bool bActive = EntityManager->IsEntityActive(Handle);
		if (bActive && (!bNeedsBody || IsBodyConnected(*Spawner, Handle)))
			return false;

		// 생성에 실패한 쌍은 소유 목록에서 먼저 제외하고 남은 쪽을 회수한다.
		Spawner->SpawnedMonsters.Remove(Handle);
		if (bActive)
			EntityManager->Defer().DestroyEntity(Handle);
		TWeakObjectPtr<ABBMassMonsterBody> RemovedBody;
		if (Spawner->BodyByEntity.RemoveAndCopyValue(Handle, RemovedBody))
			ReleaseBody(RemovedBody.Get());
		return true;
	});

	// 빈 결과도 통지하며 콜백에서 등록을 해제해도 실행 중인 델리게이트는 유지한다.
	FBBMassMonsterSpawnResult OnCompleted = Spawner->OnCompleted;
	OnCompleted.ExecuteIfBound(Request.RequestId, Request.StatsId, Handles);
}

// 콜백이 등록 맵을 변경할 수 있으므로 이전에 얻어 둔 주소를 재사용하지 않는다.
UBBMassMonsterSpawnSubsystem::FBBMassSpawner* UBBMassMonsterSpawnSubsystem::FindActiveSpawner(TObjectKey<AActor> Requester)
{
	const UWorld* World = GetWorld();
	if (!World || World->bIsTearingDown || !EntityManager) return nullptr;
	return Spawners.Find(Requester);
}

// 엔티티 생성 알림이 끝난 뒤에도 유효한 몬스터에만 표현 액터를 연결한다.
void UBBMassMonsterSpawnSubsystem::ConnectBodies(TObjectKey<AActor> Requester, TConstArrayView<FMassEntityHandle> Handles, TSubclassOf<ABBMassMonsterBody> BodyClass)
{
	for (const FMassEntityHandle Handle : Handles)
	{
		FBBMassSpawner* Spawner = FindActiveSpawner(Requester);
		if (!Spawner) return;
		if (!Spawner->SpawnedMonsters.Contains(Handle) || !EntityManager->IsEntityActive(Handle))
			continue;

		// 액터 생성 중 프래그먼트가 이동할 수 있으므로 좌표는 값으로 복사한다.
		const FTransformFragment* Transform = EntityManager->GetFragmentDataPtr<FTransformFragment>(Handle);
		if (!Transform) continue;
		const FTransform SpawnTransform = Transform->GetTransform();
		ABBMassMonsterBody* Body = AcquireBody(Handle, BodyClass, SpawnTransform);
		if (!Body) continue;

		// BeginPlay 중 요청자나 대상 엔티티가 사라지면 아직 등록하지 않은 액터만 반환한다.
		Spawner = FindActiveSpawner(Requester);
		if (!Spawner || !Spawner->SpawnedMonsters.Contains(Handle) || !EntityManager->IsEntityActive(Handle))
		{
			ReleaseBody(Body);
			continue;
		}

		FBBMassMonsterMoveFragment* Move = EntityManager->GetFragmentDataPtr<FBBMassMonsterMoveFragment>(Handle);
		FTransformFragment* CurrentTransform = EntityManager->GetFragmentDataPtr<FTransformFragment>(Handle);
		if (!Move || !CurrentTransform)
		{
			ReleaseBody(Body);
			continue;
		}

		// 오버랩이 즉시 발생해도 정리할 수 있도록 양쪽 참조와 종료 알림을 먼저 등록한다.
		Move->Body = Body;
		CurrentTransform->SetTransform(Body->GetActorTransform());
		Spawner->BodyByEntity.Add(Handle, Body);
		Body->OnEndPlay.AddUniqueDynamic(this, &UBBMassMonsterSpawnSubsystem::HandleBodyEndPlay);
		Body->BindEntity(Handle);
	}
}

// 지정한 엔티티의 표현 액터를 즉시 요청하고 결과를 복사한 뒤 요청을 해제한다.
ABBMassMonsterBody* UBBMassMonsterSpawnSubsystem::AcquireBody(FMassEntityHandle Handle, TSubclassOf<ABBMassMonsterBody> BodyClass, const FTransform& SpawnTransform)
{
	if (!IsValid(ActorSpawner) || !BodyClass) return nullptr;

	// 몬스터 액터 생성에 필요한 정보를 구성한다.
	FMassActorSpawnRequest SpawnRequest;
	SpawnRequest.MassAgent = Handle;
	SpawnRequest.Template = BodyClass.Get();
	SpawnRequest.Transform = SpawnTransform;

	// 생성 결과를 직접 확인할 때까지 요청 데이터를 유지한다.
	SpawnRequest.ActorPostSpawnDelegate.BindLambda([](const FMassActorSpawnRequestHandle&, FConstStructView)
	{
		return EMassActorSpawnRequestAction::Keep;
	});

	// Mass 액터 스포너에 생성 요청을 등록한다.
	auto RequestHandle = ActorSpawner->RequestActorSpawn(SpawnRequest);

	if (!ActorSpawner->IsSpawnRequestHandleValid(RequestHandle))
		return nullptr;

	// 등록한 생성 요청을 즉시 처리한다.
	const ESpawnRequestStatus Status = ActorSpawner->ProcessSpawnRequest(RequestHandle);

	if (!IsValid(ActorSpawner) || !ActorSpawner->IsSpawnRequestHandleValid(RequestHandle))
		return nullptr;

	// 요청을 제거하기 전에 생성 결과를 가져온다.
	AActor* SpawnedActor = ActorSpawner->GetSpawnRequest<FMassActorSpawnRequest>(RequestHandle).SpawnedActor.Get();

	ActorSpawner->RemoveActorSpawnRequest(RequestHandle);

	ABBMassMonsterBody* Body = Cast<ABBMassMonsterBody>(SpawnedActor);

	// 생성에 실패했거나 사용할 수 없는 액터를 정리한다.
	if (Status != ESpawnRequestStatus::Succeeded || !IsValid(Body) || Body->IsActorBeingDestroyed())
	{
		if (IsValid(SpawnedActor) && !SpawnedActor->IsActorBeingDestroyed())
			ActorSpawner->DestroyActor(SpawnedActor, false);

		return nullptr;
	}

	return Body;
}

// 소유 목록, 액터 핸들, 이동 프래그먼트가 모두 같은 몬스터를 가리키는지 확인한다.
bool UBBMassMonsterSpawnSubsystem::IsBodyConnected(const FBBMassSpawner& Spawner, FMassEntityHandle Handle) const
{
	const ABBMassMonsterBody* Body = Spawner.BodyByEntity.FindRef(Handle).Get();
	if (!Body || Body->IsActorBeingDestroyed() || Body->GetEntityHandle() != Handle)
		return false;
	const FBBMassMonsterMoveFragment* Move = EntityManager->GetFragmentDataPtr<FBBMassMonsterMoveFragment>(Handle);
	return Move && Move->Body.Get() == Body;
}

// 액터를 반환할 때 발생하는 EndPlay가 엔티티를 다시 제거하지 않도록 연결부터 해제한다.
void UBBMassMonsterSpawnSubsystem::ReleaseBody(ABBMassMonsterBody* Body)
{
	if (!IsValid(Body) || Body->IsActorBeingDestroyed()) return;
	const UWorld* World = GetWorld();
	if (!World || World->bIsTearingDown || !IsValid(ActorSpawner)) return;

	Body->OnEndPlay.RemoveDynamic(this, &UBBMassMonsterSpawnSubsystem::HandleBodyEndPlay);
	Body->UnbindEntity();
	ActorSpawner->DestroyActor(Body, false);
}

// 외부에서 액터가 먼저 사라지면 아직 같은 액터에 연결된 엔티티만 제거한다.
void UBBMassMonsterSpawnSubsystem::HandleBodyEndPlay(AActor* Actor, EEndPlayReason::Type EndPlayReason)
{
	ABBMassMonsterBody* Body = Cast<ABBMassMonsterBody>(Actor);
	if (!Body) return;
	const FMassEntityHandle Handle = Body->GetEntityHandle();
	for (auto& Pair : Spawners)
	{
		FBBMassSpawner& Spawner = Pair.Value;
		// 종료 중인 액터도 식별하고 예전 연결의 종료 알림은 무시한다.
		if (Spawner.BodyByEntity.FindRef(Handle).Get(true) != Body) continue;

		Spawner.BodyByEntity.Remove(Handle);
		Spawner.SpawnedMonsters.Remove(Handle);
		Body->UnbindEntity();

		// 이미 종료 중인 액터는 스포너에 다시 반환하지 않는다.
		const UWorld* World = GetWorld();
		if (World && !World->bIsTearingDown && EntityManager && EntityManager->IsEntityActive(Handle))
			EntityManager->Defer().DestroyEntity(Handle);
		return;
	}
}

// 외부에서 Mass 엔티티가 먼저 제거되면 대응하는 액터만 반환한다.
void UBBMassMonsterSpawnSubsystem::HandleEntitiesDestroyed(const FMassEntityManager& SourceManager, TConstArrayView<FMassEntityHandle> Handles)
{
	if (EntityManager.Get() != &SourceManager) return;

	// 파괴 직전 알림이므로 엔티티 제거를 다시 예약하지 않는다.
	for (const FMassEntityHandle Handle : Handles)
	{
		for (auto& Pair : Spawners)
		{
			FBBMassSpawner& Spawner = Pair.Value;
			if (!Spawner.SpawnedMonsters.Remove(Handle)) continue;

			TWeakObjectPtr<ABBMassMonsterBody> RemovedBody;
			if (Spawner.BodyByEntity.RemoveAndCopyValue(Handle, RemovedBody))
				ReleaseBody(RemovedBody.Get());
			break;
		}
	}
}

// 요청자가 소환한 엔티티 중 현재도 유효한 핸들인지 확인한다.
bool UBBMassMonsterSpawnSubsystem::IsSpawnedMonster(const AActor& Requester, FMassEntityHandle Handle) const
{
	if (!IsInGameThread() || !EntityManager) return false;
	const FBBMassSpawner* Spawner = Spawners.Find(&Requester);
	if (!Spawner || !Spawner->SpawnedMonsters.Contains(Handle))
		return false;
	return EntityManager->IsEntityActive(Handle);
}
