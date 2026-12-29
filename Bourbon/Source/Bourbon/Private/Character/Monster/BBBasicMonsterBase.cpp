#include "Character/Monster/BBBasicMonsterBase.h"

#include "Bourbon/Generated/Proto/BBMonsterStatsProto.h"
#include "Character/Monster/BBMonsterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"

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

// 유효한 일반 몬스터 행만 받아 스폰 시점의 설정을 개체에 복사한다.
bool ABBBasicMonsterBase::TryApplySpawnData(const FBBMonsterStatsProto& Stats)
{
	// 플레이 중인 몬스터의 체력과 이동 상태가 덮어써지지 않도록 한다.
	if (HasActorBegunPlay() || !IsValid(MonsterMovement)) return false;
	if (!FMath::IsFinite(Stats.GetMaxHealth()) || Stats.GetMaxHealth() < 1.0f)
		return false;
	if (!FMath::IsFinite(Stats.GetAttackPower()) || Stats.GetAttackPower() < 0.0f)
		return false;
	if (Stats.GetDropExperience() < 0) return false;
	if (!MonsterMovement->TryApplyMovementData(Stats))
		return false;

	// 이동 설정도 유효할 때만 전투 값을 확정하고 현재 체력은 BeginPlay에서 초기화한다.
	MaxHealth = Stats.GetMaxHealth();
	AttackPower = Stats.GetAttackPower();
	DropExperience = Stats.GetDropExperience();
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
	Super::BeginPlay();
}
