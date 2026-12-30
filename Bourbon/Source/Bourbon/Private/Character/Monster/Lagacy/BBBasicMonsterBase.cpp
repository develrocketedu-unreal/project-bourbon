#include "Character/Monster/Lagacy/BBBasicMonsterBase.h"

#include "Bourbon/Generated/Proto/BBMonsterStatsProto.h"
#include "Developments/LODDebugCamera/BBMonsterLODCameraSubsystem.h"
#include "Character/Monster/Lagacy/BBMonsterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/MeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/LatentActionManager.h"
#include "Engine/World.h"
#include "TimerManager.h"

// 일반 몬스터의 충돌체와 외형, 추적 이동 컴포넌트를 구성한다.
ABBBasicMonsterBase::ABBBasicMonsterBase()
{
	// 추적은 이동 컴포넌트에서만 갱신하므로 별도의 Pawn 틱과 AI 컨트롤러를 사용하지 않는다.
	PrimaryActorTick.bCanEverTick = false;
	AutoPossessAI = EAutoPossessAI::Disabled;

	// 이동 중 충돌을 캡슐 하나로 판정해 메시가 바뀌어도 이동 범위를 유지한다.
	CollisionCapsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("CollisionCapsule"));
	CollisionCapsule->InitCapsuleSize(34.0f, 88.0f);

	// 몬스터끼리는 통과하고 플레이어와의 접촉은 오버랩으로 판정한다.
	CollisionCapsule->SetCollisionProfileName(TEXT("MonsterPawn"));
	CollisionCapsule->SetGenerateOverlapEvents(true);
	SetRootComponent(CollisionCapsule);

	// 몬스터별 블루프린트에서 외형을 지정할 수 있도록 메시 애셋은 비워 두고 충돌은 캡슐에 맡긴다.
	MonsterMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("MonsterMesh"));
	MonsterMesh->SetupAttachment(CollisionCapsule);
	MonsterMesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);

	// 이동 컴포넌트가 루트 캡슐을 직접 움직여 Pawn 전체에 위치를 반영한다.
	MonsterMovement = CreateDefaultSubobject<UBBMonsterMovementComponent>(TEXT("MonsterMovement"));
	MonsterMovement->SetUpdatedComponent(CollisionCapsule);
}

// Pawn의 이동 상태를 조회할 때 전용 이동 컴포넌트를 반환한다.
UPawnMovementComponent* ABBBasicMonsterBase::GetMovementComponent() const
{
	return MonsterMovement;
}

// 카메라 시야 판정에 사용할 캡슐과 메시의 월드 경계를 반환한다.
FBox ABBBasicMonsterBase::GetMonsterLODBounds() const
{
	// 숨겨진 메시도 다시 화면에 진입할 수 있도록 렌더 여부와 무관하게 캐시된 경계를 합친다.
	FBox CombinedBounds(ForceInit);
	if (IsValid(CollisionCapsule))
		CombinedBounds += CollisionCapsule->Bounds.GetBox();

	// 화면 밖에서는 숨길 때 저장한 메시만 조회해 매 프레임 전체 컴포넌트를 탐색하지 않는다.
	const auto AddMeshBounds = [&CombinedBounds](const UMeshComponent* VisualMesh)
	{
		if (VisualMesh && VisualMesh->IsRegistered())
			CombinedBounds += VisualMesh->Bounds.GetBox();
	};
	if (bMeshesSuspended)
	{
		for (const FBBMeshLODState& SavedState : MeshLODStates)
			AddMeshBounds(SavedState.Mesh.Get());
	}
	else
		ForEachComponent<UMeshComponent>(false, AddMeshBounds);
	return CombinedBounds;
}

// 화면 경계를 넘을 때 메시 표시와 시뮬레이션 주기를 함께 전환한다.
void ABBBasicMonsterBase::ApplyCameraLOD(bool bOffscreen)
{
	if (bInPool || bMeshesSuspended == bOffscreen) return;
	SetMeshesSuspended(bOffscreen);
	if (IsValid(MonsterMovement))
		MonsterMovement->ApplySimulationLOD(bOffscreen);
}

// 화면 밖과 풀 대기 중에는 메시를 숨기고 복귀할 때 기존 표시와 틱을 복원한다.
void ABBBasicMonsterBase::SetMeshesSuspended(bool bSuspend)
{
	// 이미 화면 밖인 몬스터를 회수할 때 원래 설정을 덮어쓰지 않는다.
	if (bMeshesSuspended == bSuspend) return;
	bMeshesSuspended = bSuspend;
	if (bSuspend)
	{
		// 블루프린트에 추가된 메시도 각각 처리해 자식 컴포넌트의 숨김 설정을 보존한다.
		const TInlineComponentArray<UMeshComponent*> VisualMeshes(this);
		for (UMeshComponent* VisualMesh : VisualMeshes)
		{
			if (!IsValid(VisualMesh)) continue;
			FBBMeshLODState& SavedState = MeshLODStates.AddDefaulted_GetRef();
			SavedState.Mesh = VisualMesh;
			SavedState.bRestoreVisibility = !VisualMesh->bHiddenInGame;
			SavedState.bRestoreTick = VisualMesh->IsComponentTickEnabled();
			VisualMesh->SetHiddenInGame(true);
			VisualMesh->SetComponentTickEnabled(false);
		}
		return;
	}

	// 원래 숨겨져 있거나 틱이 꺼진 메시의 설정은 그대로 유지한다.
	for (const FBBMeshLODState& SavedState : MeshLODStates)
	{
		UMeshComponent* VisualMesh = SavedState.Mesh.Get();
		if (!VisualMesh) continue;
		if (SavedState.bRestoreVisibility)
			VisualMesh->SetHiddenInGame(false);
		if (SavedState.bRestoreTick)
			VisualMesh->SetComponentTickEnabled(true);
	}
	MeshLODStates.Reset();
}

// 유효한 일반 몬스터 행만 받아 스폰 시점의 설정을 개체에 복사한다.
bool ABBBasicMonsterBase::TryApplySpawnData(const FBBMonsterStatsProto& Stats)
{
	// 첫 생성 직전과 풀 대기 중에만 스탯을 교체한다.
	if (HasActorBegunPlay() && !bInPool) return false;
	if (!IsValid(MonsterMovement)) return false;
	if (!FMath::IsFinite(Stats.GetMaxHealth()) || Stats.GetMaxHealth() < 1.0f)
		return false;
	if (!FMath::IsFinite(Stats.GetAttackPower()) || Stats.GetAttackPower() < 0.0f)
		return false;
	if (Stats.GetDropExperience() < 0) return false;
	if (!MonsterMovement->TryApplyMovementData(Stats))
		return false;

	// 이동 설정도 유효할 때만 전투 값을 확정하고 현재 체력은 등장할 때 초기화한다.
	MaxHealth = Stats.GetMaxHealth();
	AttackPower = Stats.GetAttackPower();
	DropExperience = Stats.GetDropExperience();
	return true;
}

// 풀에서 대기하는 동안 전투와 이동, 충돌을 멈춘다.
bool ABBBasicMonsterBase::TryEnterPool()
{
	if (bInPool || !HasActorBegunPlay()) return false;
	if (!IsValid(MonsterMovement) || !IsValid(MonsterMesh))
		return false;

	// 충돌 종료 이벤트에서도 이 개체를 전투 대상으로 선택하지 않도록 먼저 상태를 비운다.
	bInPool = true;
	// 전투 격자와 별개로 관찰 대상에서 빼서 풀의 숨김 상태를 유지한다.
	if (auto* Camera = UWorld::GetSubsystem<UBBMonsterLODCameraSubsystem>(GetWorld()))
		Camera->UnregisterActor(this);
	CurrentHealth = 0.0f;
	bHasAttackTicket = false;

	// 화면 밖에서 바로 회수한 경우에도 모든 메시의 틱을 다음 소환까지 중지한다.
	SetMeshesSuspended(true);
	bRestoreActorTick = IsActorTickEnabled();
	MonsterMovement->PauseForPool();
	if (!IsValid(this) || !IsValid(MonsterMesh)) return false;
	SetActorTickEnabled(false);
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	if (!IsValid(this) || !GetWorld()) return false;

	// 이전 소환에서 예약한 수명과 지연 동작이 새 소환에 영향을 주지 않게 한다.
	SetLifeSpan(0.0f);
	GetWorldTimerManager().ClearAllTimersForObject(this);
	GetWorld()->GetLatentActionManager().RemoveActionsForObject(this);
	return true;
}

// 새 스탯과 위치를 모두 적용한 개체만 다시 전투에 참여시킨다.
bool ABBBasicMonsterBase::TryLeavePool(const FBBMonsterStatsProto& Stats, const FTransform& SpawnTransform)
{
	if (!bInPool || !IsValid(MonsterMesh)) return false;
	if (!TryApplySpawnData(Stats)) return false;

	// 지연 생성과 같은 루트 변환을 적용하고 이전 위치의 오버랩을 피하기 위해 충돌을 나중에 켠다.
	const ABBBasicMonsterBase* Defaults = GetClass()->GetDefaultObject<ABBBasicMonsterBase>();
	const FTransform RootTransform = Defaults->GetRootComponent()->GetRelativeTransform() * SpawnTransform;
	if (!SetActorTransform(RootTransform, false, nullptr, ETeleportType::TeleportPhysics))
		return false;

	// 재사용 때는 BeginPlay가 반복되지 않으므로 새 전투 상태와 격자 등록을 직접 복원한다.
	CurrentHealth = MaxHealth;
	bHasAttackTicket = false;
	bInPool = false;
	SetLifeSpan(Defaults->InitialLifeSpan);
	SetActorTickEnabled(bRestoreActorTick);
	SetMeshesSuspended(false);
	SetActorHiddenInGame(false);
	// 풀에서 복귀할 때는 BeginPlay가 반복되지 않으므로 새 위치로 다시 등록한다.
	if (auto* Camera = UWorld::GetSubsystem<UBBMonsterLODCameraSubsystem>(GetWorld()))
		Camera->RegisterActor(this);
	MonsterMovement->ResumeFromPool();
	if (!IsValid(this)) return false;
	SetActorEnableCollision(true);
	return true;
}

// 블루프린트 외형의 충돌과 개체별 전투 상태를 초기화한다.
void ABBBasicMonsterBase::BeginPlay()
{
	// 블루프린트에 추가한 기본 스태틱 메시가 이동 캡슐 대신 플레이어나 몬스터를 막지 않게 한다.
	const TInlineComponentArray<UStaticMeshComponent*> VisualMeshes(this);
	for (UStaticMeshComponent* VisualMesh : VisualMeshes)
	{
		if (VisualMesh->GetCollisionProfileName() != UCollisionProfile::BlockAllDynamic_ProfileName)
			continue;

		FCollisionResponseContainer Responses = VisualMesh->GetCollisionResponseToChannels();
		Responses.SetResponse(ECC_Pawn, ECR_Ignore);
		Responses.SetResponse(CollisionCapsule->GetCollisionObjectType(), ECR_Ignore);
		VisualMesh->SetCollisionResponseToChannels(Responses);
	}

	// 유효하지 않은 설정으로 체력이 음수가 되거나 보상이 차감되는 일을 막는다.
	MaxHealth = FMath::IsFinite(MaxHealth) ? FMath::Max(MaxHealth, 1.0f) : 1.0f;
	AttackPower = FMath::IsFinite(AttackPower) ? FMath::Max(AttackPower, 0.0f) : 0.0f;
	DropExperience = FMath::Max(DropExperience, 0);

	// 블루프린트의 BeginPlay에서도 초기 체력과 티켓 상태를 바로 읽을 수 있게 한다.
	CurrentHealth = MaxHealth;
	bHasAttackTicket = false;
	// 전투 격자의 생성 여부와 무관하게 배치 및 소환된 몬스터를 관찰한다.
	if (auto* Camera = UWorld::GetSubsystem<UBBMonsterLODCameraSubsystem>(GetWorld()))
		Camera->RegisterActor(this);
	Super::BeginPlay();
}

// 월드에서 제거될 때 메시의 표시와 틱 설정을 복원한다.
void ABBBasicMonsterBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 레벨을 벗어난 액터가 다음 시야 판정에 남지 않도록 등록을 해제한다.
	if (auto* Camera = UWorld::GetSubsystem<UBBMonsterLODCameraSubsystem>(GetWorld()))
		Camera->UnregisterActor(this);
	SetMeshesSuspended(false);
	Super::EndPlay(EndPlayReason);
}
