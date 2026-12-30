#include "BBMassEntity/Representation/BBMassMonsterBody.h"

#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "MassActorSubsystem.h"

// 몬스터의 충돌 캡슐과 외형을 표시할 메시를 준비한다.
ABBMassMonsterBody::ABBMassMonsterBody()
{
	PrimaryActorTick.bCanEverTick = false;

	// BP에서 외형에 맞춘 캡슐 크기와 충돌 응답을 소환 시 엔티티에 복사한다.
	CollisionCapsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("CollisionCapsule"));
	CollisionCapsule->SetCollisionProfileName(TEXT("MonsterPawn"));
	CollisionCapsule->SetGenerateOverlapEvents(false);
	SetRootComponent(CollisionCapsule);

	// 메시는 캡슐 중심에서의 상대 위치를 보존한다.
	MonsterMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("MonsterMesh"));
	MonsterMesh->SetupAttachment(CollisionCapsule);
	MonsterMesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
}

// 편집용 캡슐은 스폰 검사에 사용하고 렌더링 액터의 컴포넌트는 피격 대상으로 등록하지 않는다.
void ABBMassMonsterBody::PreInitializeComponents()
{
	Super::PreInitializeComponents();

	// Mass가 액터 단위 충돌을 다시 활성화해도 표시 전용 컴포넌트의 충돌은 꺼진 상태로 둔다.
	ForEachComponent<UPrimitiveComponent>(false, [](UPrimitiveComponent* Component)
	{
		Component->SetGenerateOverlapEvents(false);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	});
}

// LOD 변경으로 교체되는 액터에 이전 개체의 핸들이 남지 않도록 엔진 매핑을 조회한다.
FMassEntityHandle ABBMassMonsterBody::GetEntityHandle() const
{
	UMassActorSubsystem* Actors = UWorld::GetSubsystem<UMassActorSubsystem>(GetWorld());
	return Actors ? Actors->GetEntityHandleFromActor(TObjectKey<const AActor>(this)) : FMassEntityHandle();
}
