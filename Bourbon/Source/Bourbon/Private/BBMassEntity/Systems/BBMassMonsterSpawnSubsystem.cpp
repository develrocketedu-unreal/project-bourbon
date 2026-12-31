#include "BBMassEntity/Systems/BBMassMonsterSpawnSubsystem.h"

#include "BBMassEntity/Data/Fragments/BBMassMonsterMoveFragment.h"
#include "BBMassEntity/Data/Tags/BBMassMonsterStateTags.h"
#include "BBMassEntity/Data/Traits/BBMassMonsterTrait.h"
#include "BBMassEntity/Representation/BBMassMonsterBody.h"
#include "BBProtoSubsystem.h"
#include "Avoidance/MassAvoidanceFragments.h"
#include "Bourbon/Generated/Proto/BBMonsterStatsProto.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Mass/EntityFragments.h"
#include "MassActorSubsystem.h"
#include "MassCommandBuffer.h"
#include "MassCommonFragments.h"
#include "MassEntityConfigAsset.h"
#include "MassEntityManager.h"
#include "MassEntityTemplate.h"
#include "MassLODFragments.h"
#include "MassMovementFragments.h"
#include "MassNavigationFragments.h"
#include "MassRepresentationFragments.h"
#include "MassSpawnerSubsystem.h"
#include "SmoothOrientation/MassSmoothOrientationFragments.h"
#include "Steering/MassSteeringFragments.h"
#include "Utilities/GameInstanceUtility.h"
#include "Utilities/KzLog.h"

namespace
{
	// 전투와 이동에 사용할 수 없는 행은 캐시에 넣기 전에 걸러낸다.
	bool IsValidMonsterStats(const FBBMonsterStatsProto& Stats)
	{
		if (Stats.GetId() <= 0 || Stats.GetDropExperience() < 0) return false;
		if (!FMath::IsFinite(Stats.GetMaxHealth()) || Stats.GetMaxHealth() < 1.0f)
			return false;

		// 이동하지 않는 몬스터도 소환할 수 있도록 속도 0은 허용한다.
		for (const float Value : {Stats.GetAttackPower(), Stats.GetMoveSpeed(), Stats.GetStopDistance()})
		{
			if (!FMath::IsFinite(Value) || Value < 0.0f) return false;
		}
		// 내장 MoveTarget의 속도는 정수 cm/s 범위에서 표현된다.
		if (Stats.GetMoveSpeed() > MAX_int16) return false;
		return true;
	}

	// 엔진 이동, 조향 및 회피 프로세서가 실제로 처리할 수 있는 템플릿인지 확인한다.
	bool HasMonsterMovement(const FMassEntityTemplateData& Data)
	{
		// 애니메이션이나 별도 이동 프로세서가 좌표를 처리하는 구성은 사용하지 않는다.
		if (!Data.HasTag<FMassCodeDrivenMovementTag>() || Data.HasTag<FMassCustomMovementTag>())
			return false;
		if (!Data.HasFragment<FMassVelocityFragment>() || !Data.HasFragment<FMassDesiredMovementFragment>() || !Data.HasFragment<FMassForceFragment>() || !Data.HasConstSharedFragment<FMassMovementParameters>())
			return false;
		if (!Data.HasFragment<FMassMoveTargetFragment>() || !Data.HasFragment<FMassSteeringFragment>() || !Data.HasFragment<FMassStandingSteeringFragment>() || !Data.HasFragment<FMassGhostLocationFragment>())
			return false;
		if (!Data.HasConstSharedFragment<FMassMovingSteeringParameters>() || !Data.HasConstSharedFragment<FMassStandingSteeringParameters>() || !Data.HasConstSharedFragment<FMassSmoothOrientationParameters>())
			return false;
		if (!Data.HasFragment<FAgentRadiusFragment>() || !Data.HasFragment<FMassNavigationObstacleGridCellLocationFragment>() || !Data.HasFragment<FMassNavigationEdgesFragment>())
			return false;
		if (!Data.HasConstSharedFragment<FMassMovingAvoidanceParameters>() || !Data.HasConstSharedFragment<FMassStandingAvoidanceParameters>())
			return false;
		return true;
	}

	// 표현 액터를 생성하지 않고 기본 캡슐의 크기와 충돌 응답을 읽는다.
	bool CacheMonsterCapsule(UClass* BodyClass, FBBMassMonsterCollisionFragment& Collision)
	{
		if (!IsValid(BodyClass) || BodyClass->HasAnyClassFlags(CLASS_Abstract) || !BodyClass->IsChildOf(ABBMassMonsterBody::StaticClass()))
			return false;
		const ABBMassMonsterBody* BodyDefaults = BodyClass->GetDefaultObject<ABBMassMonsterBody>();
		if (!IsValid(BodyDefaults)) return false;
		const UCapsuleComponent* Capsule = Cast<UCapsuleComponent>(BodyDefaults->GetRootComponent());
		if (!IsValid(Capsule)) return false;

		float Radius = 0.0f;
		float HalfHeight = 0.0f;
		Capsule->GetUnscaledCapsuleSize(Radius, HalfHeight);

		// 캡슐 크기 검증
		if (!FMath::IsFinite(Radius) || !FMath::IsFinite(HalfHeight)) return false;
		if (Radius <= 0.0f || HalfHeight < Radius) return false;
		Collision.Radius = Radius;
		Collision.HalfHeight = HalfHeight;
		Collision.Channel = Capsule->GetCollisionObjectType();
		Collision.Responses = Capsule->GetCollisionResponseToChannels();
		return true;
	}

	// 한 요청 안에서는 반경 계산과 충돌 검사 조건을 모든 후보가 공유한다.
	struct FBBMassMonsterSpawnQuery
	{
		// 최초 소환과 재배치에서 같은 충돌 응답과 지면 탐색 횟수를 사용한다.
		FBBMassMonsterSpawnQuery(const FBBMassMonsterSpawnArea& Area, const FBBMassMonsterCollisionFragment& Collision, float Radius, float HalfHeight)
			: MinRadiusSquared(FMath::Square(double(Area.MinSpawnRadius)))
			, MaxRadiusSquared(FMath::Square(double(Area.MaxSpawnRadius)))
			, VerticalOffset(FVector::UpVector * Area.GroundSearchHeight)
			, Clearance(Area.SpawnClearance)
			, Shape(FCollisionShape::MakeCapsule(Radius, FMath::Max(Radius, HalfHeight)))
			, Channel(Collision.Channel)
			, Responses(Collision.Responses)
			, MaxAttempts(FMath::Clamp(Area.MaxSpawnAttempts, 1, 64))
		{
		}

		// 각 몬스터에 허용된 횟수만큼만 바닥과 장애물을 검사한다.
		bool TryFindSpawnTransform(const UWorld& World, const FVector& Center, const FCollisionQueryParams& Query, FTransform& OutTransform, const FVector& Forward = FVector::ZeroVector) const
		{
			int32 AttemptsLeft = MaxAttempts;
			while (!TryCandidate(World, Center, Query, Forward, OutTransform))
			{
				if (--AttemptsLeft == 0) return false;
			}
			return true;
		}

	private:
		double MinRadiusSquared;
		double MaxRadiusSquared;
		FVector VerticalOffset;
		float Clearance;
		FCollisionShape Shape;
		ECollisionChannel Channel;
		FCollisionResponseParams Responses;
		int32 MaxAttempts;

		// 플레이어 주변 고리 안의 후보 하나를 추첨해 바닥과 장애물을 검사한다.
		bool TryCandidate(const UWorld& World, const FVector& Center, const FCollisionQueryParams& Query, const FVector& Forward, FTransform& OutTransform) const
		{
			// 반경의 제곱을 균등 추첨하면 고리 안쪽과 바깥쪽의 단위 면적당 밀도가 같다.
			const double Angle = FMath::FRandRange(0.0, UE_DOUBLE_TWO_PI);
			FVector Direction(FMath::Cos(Angle), FMath::Sin(Angle), 0.0);
			// 재배치할 때만 후방 후보를 반대편으로 옮겨 진행 방향의 반원에 분산한다.
			if (FVector::DotProduct(Direction, Forward) < 0.0)
				Direction = -Direction;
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
	MaxCachedMoveSpeed = 0.0f;
	CachedDefinitions.Reset();
	EntityManager.Reset();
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
		Cached.MoveSpeed = Stats->GetMoveSpeed();
		Cached.StopDistance = Stats->GetStopDistance();
		MaxCachedMoveSpeed = FMath::Max(MaxCachedMoveSpeed, Cached.MoveSpeed);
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

	// 한 종류의 기본 캡슐과 표현 액터는 같은 고품질 클래스에서 결정한다.
	const auto* Trait = Cast<UBBMassMonsterTrait>(Config->FindTrait(UBBMassMonsterTrait::StaticClass()));
	if (!Trait)
	{
		KzLog::LogWarning(TEXT("Missing BBMassMonsterTrait. Config=%s"), *Config->GetPathName());
		return INDEX_NONE;
	}
	const auto& HighActor = Trait->HighResTemplateActor.IsNull() ? Definition.BodyClass : Trait->HighResTemplateActor;
	UClass* HighClass = HighActor.LoadSynchronous();
	FBBMassCachedMonsterDefinition Cached;
	Cached.Source = Definition;
	if (!HighActor.IsNull() && !CacheMonsterCapsule(HighClass, Cached.Collision))
	{
		KzLog::LogWarning(TEXT("Invalid monster representation or capsule. Class=%s"), *HighActor.ToString());
		return INDEX_NONE;
	}

	// 하나의 템플릿에 속도가 다른 스탯 행을 소환할 수 있도록 공통 상한을 전달한다.
	Cached.EntityConfig = Trait->CreateRuntimeConfig(*this, *Config, HighClass, MaxCachedMoveSpeed);
	if (!Cached.EntityConfig) return INDEX_NONE;
	const FMassEntityTemplate& EntityTemplate = Cached.EntityConfig->GetOrCreateEntityTemplate(*GetWorld());
	const FMassEntityTemplateData& Data = EntityTemplate.GetTemplateData();
	const bool bNeedsRepresentation = HighClass && !GetWorld()->IsNetMode(NM_DedicatedServer);
	const bool bHasGameplay = Data.HasTag<FBBMassMonsterChaseTag>() && Data.HasFragment<FTransformFragment>() && Data.HasFragment<FBBMassMonsterFragment>() && Data.HasFragment<FBBMassMonsterMoveFragment>() && Data.HasFragment<FBBMassMonsterCollisionFragment>();
	const bool bHasLOD = Data.HasFragment<FMassViewerInfoFragment>() && Data.HasFragment<FMassSimulationLODFragment>() && Data.HasFragment<FMassSimulationVariableTickFragment>();
	const bool bHasRepresentation = Data.HasFragment<FMassActorFragment>() && Data.HasFragment<FMassRepresentationFragment>() && Data.HasFragment<FMassRepresentationLODFragment>();
	if (!EntityTemplate.IsValid() || !bHasGameplay || !bHasLOD || (bNeedsRepresentation && !bHasRepresentation))
	{
		KzLog::LogWarning(TEXT("Missing monster or native LOD fragments. Config=%s"), *Config->GetPathName());
		return INDEX_NONE;
	}
	if (!HasMonsterMovement(Data))
	{
		KzLog::LogWarning(TEXT("Incomplete Mass monster movement. Check code-driven Movement, Steering, Smooth Orientation, Navigation Obstacle and Avoidance. Config=%s"), *Config->GetPathName());
		return INDEX_NONE;
	}
	Cached.EntityTemplate = EntityTemplate.AsShared();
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

// 요청자가 종료될 때 엔티티만 제거하고 액터와 대기 중인 생성 요청은 Mass가 회수한다.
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

	// 주변 소환에만 영역과 캡슐이 필요하고, 지정 좌표는 한 개 또는 수량만큼만 허용한다.
	if (SpawnTransforms.IsEmpty())
	{
		if (!Spawner->Area.IsValid() || Definition.Collision.Radius <= 0.0f)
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
	const FBBMassMonsterSpawnQuery Search(Area, Definition.Collision, Definition.Collision.Radius, Definition.Collision.HalfHeight);
	const FVector Center = PlayerPawn->GetActorLocation();
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(MassMonsterSpawnGround), false, PlayerPawn);
	Request.Transforms.Reserve(Request.SpawnCount);
	for (int32 Index = 0; Index < Request.SpawnCount; ++Index)
	{
		FTransform SpawnTransform;
		if (Search.TryFindSpawnTransform(World, Center, Query, SpawnTransform))
			Request.Transforms.Add(SpawnTransform);
	}

	if (Request.Transforms.Num() < Request.SpawnCount)
		KzLog::LogWarning(TEXT("Mass monster spawn positions unavailable. RequestId=%lld, StatsId=%d, Found=%d, Requested=%d"), Request.RequestId, Request.StatsId, Request.Transforms.Num(), Request.SpawnCount);
}

// 원래 소환자의 반경과 지면 검사 설정을 사용해 플레이어 전방에서 이동할 위치를 찾는다.
bool UBBMassMonsterSpawnSubsystem::TryFindRelocationTransform(const FBBMassMonsterMoveFragment& Move, const FBBMassMonsterCollisionFragment& Collision, const FVector& Scale, const FVector& Center, const FVector& Forward, const FCollisionQueryParams& Query, FTransform& OutTransform) const
{
	const FBBMassSpawner* Spawner = Spawners.Find(Move.Spawner);
	if (!Spawner || !Spawner->Area.IsValid()) return false;
	FBBMassMonsterSpawnArea Area = Spawner->Area;

	// 지정 좌표로 소환한 몬스터도 피격 판정과 같은 크기의 캡슐로 지면을 검사한다.
	const FVector AbsScale = Scale.GetAbs();
	const float Radius = Collision.Radius * FMath::Min(AbsScale.X, AbsScale.Y);
	const float HalfHeight = Collision.HalfHeight * AbsScale.Z;
	if (!FMath::IsFinite(Radius) || !FMath::IsFinite(HalfHeight) || Radius <= 0.0f || HalfHeight <= 0.0f)
		return false;

	// 도착 즉시 멈추거나 잠금 해제 직후 다시 재배치되는 지점은 후보에서 제외한다.
	Area.MinSpawnRadius = FMath::Max(Area.MinSpawnRadius, Move.StopDistance + Move.ArrivalTolerance + Radius);
	Area.MaxSpawnRadius = FMath::Min(Area.MaxSpawnRadius, Move.RelocationDistance - Radius);
	if (Area.MaxSpawnRadius < Area.MinSpawnRadius) return false;

	const FBBMassMonsterSpawnQuery Search(Area, Collision, Radius, HalfHeight);
	if (!Search.TryFindSpawnTransform(GetWorldRef(), Center, Query, OutTransform, Forward))
		return false;
	OutTransform.SetScale3D(Scale);
	return true;
}

// 표시 액터가 없는 등급도 동일한 몬스터이므로 엔티티 생성 결과만 통지한다.
void UBBMassMonsterSpawnSubsystem::SpawnBatch(FBBMassMonsterSpawnRequest& Request)
{
	FBBMassSpawner* Spawner = Spawners.Find(Request.Requester);
	if (!Spawner) return;

	// 캐시는 월드가 끝날 때까지 유지하고 요청자는 등록 시 확정한 설정을 사용한다.
	const FBBMassCachedMonster& Cached = MonstersByStatsId.FindChecked(Request.StatsId);
	const FBBMassCachedMonsterDefinition& Definition = CachedDefinitions[Spawner->DefinitionIndices.FindChecked(Cached.Type)];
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
			// 템플릿의 도착 허용 오차는 유지하고 스탯 행에 해당하는 설정만 덮어쓴다.
			FBBMassMonsterMoveFragment& Move = EntityManager->GetFragmentDataChecked<FBBMassMonsterMoveFragment>(Handle);
			Move.MoveSpeed = Cached.MoveSpeed;
			Move.StopDistance = Cached.StopDistance;
			Move.Spawner = Request.Requester;
			// 멀리 있는 몬스터도 표현 액터가 있는 경우와 같은 크기로 판정한다.
			EntityManager->GetFragmentDataChecked<FBBMassMonsterCollisionFragment>(Handle) = Definition.Collision;
			// 직접 좌표로 소환한 경우에도 피격 판정과 같은 수평 배율을 회피 반경에 적용한다.
			const FVector Scale = Transform.GetScale3D().GetAbs();
			const float Radius = Definition.Collision.Radius * FMath::Min(Scale.X, Scale.Y);
			if (FMath::IsFinite(Radius) && Radius > 0.0f)
				EntityManager->GetFragmentDataChecked<FAgentRadiusFragment>(Handle).Radius = Radius;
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
	}

	// 생성 알림으로 등록 맵이 바뀌거나 엔티티가 제거될 수 있어 완료 직전에 다시 확인한다.
	Spawner = Spawners.Find(Request.Requester);
	if (!Spawner || !EntityManager || !GetWorld() || GetWorld()->bIsTearingDown)
		return;
	Handles.RemoveAll([this, Spawner](FMassEntityHandle Handle)
	{
		if (!Spawner->SpawnedMonsters.Contains(Handle)) return true;
		if (EntityManager->IsEntityActive(Handle)) return false;
		Spawner->SpawnedMonsters.Remove(Handle);
		return true;
	});

	// 빈 결과도 전달하며 콜백에서 등록을 해제해도 델리게이트가 유지되도록 복사한다.
	FBBMassMonsterSpawnResult OnCompleted = Spawner->OnCompleted;
	OnCompleted.ExecuteIfBound(Request.RequestId, Request.StatsId, Handles);
}

// 표현 액터와 대기 요청 정리는 엔진의 Representation Fragment 제거 옵저버가 담당한다.
void UBBMassMonsterSpawnSubsystem::HandleEntitiesDestroyed(const FMassEntityManager& SourceManager, TConstArrayView<FMassEntityHandle> Handles)
{
	if (EntityManager.Get() != &SourceManager) return;

	for (const FMassEntityHandle Handle : Handles)
	{
		for (auto& Pair : Spawners)
		{
			if (Pair.Value.SpawnedMonsters.Remove(Handle)) break;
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

// 액터의 월드 충돌에 의존하지 않고 요청이 있을 때만 엔티티의 캡슐을 검사한다.
bool UBBMassMonsterSpawnSubsystem::FindMonstersInSweep(const AActor& Requester, const FVector& Start, const FVector& End, float Radius, TArray<FMassEntityHandle>& Handles) const
{
	Handles.Reset();
	if (!IsInGameThread() || !EntityManager || EntityManager->IsProcessing())
		return false;
	if (Start.ContainsNaN() || End.ContainsNaN() || !FMath::IsFinite(Radius) || Radius < 0.0f)
		return false;
	const FBBMassSpawner* Spawner = Spawners.Find(&Requester);
	if (!Spawner) return false;

	// 삭제 대기 중인 개체와 캡슐이 없는 데이터 전용 개체를 결과에서 제외한다.
	for (const FMassEntityHandle Handle : Spawner->SpawnedMonsters)
	{
		if (!EntityManager->IsEntityActive(Handle)) continue;
		const auto* Monster = EntityManager->GetFragmentDataPtr<FBBMassMonsterFragment>(Handle);
		if (!Monster || Monster->bPendingDespawn || Monster->CurrentHealth <= 0.0f) continue;
		const auto* Collision = EntityManager->GetFragmentDataPtr<FBBMassMonsterCollisionFragment>(Handle);
		const auto* Transform = EntityManager->GetFragmentDataPtr<FTransformFragment>(Handle);
		if (Collision && Transform && Collision->IntersectsSweep(Transform->GetTransform(), Start, End, Radius))
			Handles.Add(Handle);
	}
	return true;
}
