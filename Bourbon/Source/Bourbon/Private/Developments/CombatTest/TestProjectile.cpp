#include "Developments/CombatTest/TestProjectile.h"

#include "Character/Hero/HeroCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Developments/CombatTest/CombatTestUtility.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Utilities/CombatUtility.h"

ATestProjectile::ATestProjectile()
{
	InitialLifeSpan = 5.0f;
	USphereComponent* Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	SetRootComponent(Sphere);
	Sphere->InitSphereRadius(ProjectileRadius);
	Sphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Sphere->SetCollisionObjectType(ECC_WorldDynamic);
	Sphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	Sphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Sphere->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Sphere->SetGenerateOverlapEvents(true);
	Sphere->OnComponentBeginOverlap.AddDynamic(this, &ATestProjectile::OnOverlap);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Ball(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UStaticMeshComponent* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ball"));
	CombatTestUtility::ConfigureShape(Mesh, Sphere, Ball.Object, FVector::ZeroVector, FVector(ProjectileRadius / 50.0f));

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->SetUpdatedComponent(Sphere);
	Movement->ProjectileGravityScale = 0.0f;
	Movement->OnProjectileStop.AddDynamic(this, &ATestProjectile::OnStopped);
}

void ATestProjectile::InitializeShot(float Speed, float InAttackPower, bool bInCanParry)
{
	AttackPower = InAttackPower;
	bCanParry = bInCanParry;
	Movement->InitialSpeed = Speed;
	Movement->Velocity = FVector::ForwardVector;
	FindComponentByClass<UStaticMeshComponent>()->SetVectorParameterValueOnMaterials(TEXT("Color"), FVector(2.0f, 0.04f, 0.01f));
}

void ATestProjectile::OnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	AHeroCharacter* HeroCharacter = Cast<AHeroCharacter>(OtherActor);
	if (!HeroCharacter || IsActorBeingDestroyed() || OtherComponent != HeroCharacter->GetCapsuleComponent())
	{
		return;
	}

	SetActorEnableCollision(false);
	const FCombatHitContext HitContext(FCombatUnit(GetOwner()), FCombatUnit(HeroCharacter), AttackPower, GetActorForwardVector(), bCanParry);
	CombatTestUtility::ShowHitResult(*HeroCharacter, CombatUtility::ResolveHit(GetWorld(), HitContext), TEXT("RangedTestActor"));
	Destroy();
}

void ATestProjectile::OnStopped(const FHitResult& Hit)
{
	Destroy();
}
