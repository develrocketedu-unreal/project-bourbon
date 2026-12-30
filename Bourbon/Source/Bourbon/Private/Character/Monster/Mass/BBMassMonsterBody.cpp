#include "Character/Monster/Mass/BBMassMonsterBody.h"

#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/CollisionProfile.h"

// 몬스터의 충돌 캡슐과 외형을 표시할 메시를 준비한다.
ABBMassMonsterBody::ABBMassMonsterBody()
{
	PrimaryActorTick.bCanEverTick = false;

	// 몬스터의 물리적 충돌 범위를 구성한다.
	CollisionCapsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("CollisionCapsule"));
	CollisionCapsule->SetCollisionProfileName(TEXT("MonsterPawn"));
	CollisionCapsule->SetGenerateOverlapEvents(false);
	SetRootComponent(CollisionCapsule);

	// 충돌은 캡슐에서 처리하고 메시에는 외형만 담당시킨다.
	MonsterMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("MonsterMesh"));
	MonsterMesh->SetupAttachment(CollisionCapsule);
	MonsterMesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
}

// 소환 기록과 핸들이 모두 준비된 뒤에만 오버랩 이벤트를 허용한다.
void ABBMassMonsterBody::BindEntity(FMassEntityHandle _EntityHandle)
{
	EntityHandle = _EntityHandle;
	CollisionCapsule->SetGenerateOverlapEvents(true);

	// 이동하기 전부터 캡슐과 겹쳐 있던 대상도 감지한다.
	CollisionCapsule->UpdateOverlaps();
}

// 반환 대기 중인 액터가 이전 몬스터의 이벤트를 처리하지 않도록 연결을 해제한다.
void ABBMassMonsterBody::UnbindEntity()
{
	EntityHandle = FMassEntityHandle();
	CollisionCapsule->SetGenerateOverlapEvents(false);
}

// 현재 연결된 MassEntity의 핸들을 반환한다.
FMassEntityHandle ABBMassMonsterBody::GetEntityHandle() const
{
	return EntityHandle;
}
