#include "Developments/CombatTest/RangedTestActor.h"

#include "Character/Hero/HeroCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Developments/CombatTest/CombatTestUtility.h"
#include "Developments/CombatTest/TestProjectile.h"
#include "DrawDebugHelpers.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float MuzzleHeight = 48.0f;
}

ARangedTestActor::ARangedTestActor()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	Base = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Base"));
	CombatTestUtility::ConfigureShape(Base, RootComponent, Cylinder.Object, FVector(0.0f, 0.0f, 7.0f), FVector(0.94f, 0.94f, 0.14f));
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	CombatTestUtility::ConfigureShape(Body, RootComponent, Cube.Object, FVector(0.0f, 0.0f, MuzzleHeight), FVector(0.58f, 0.58f, 0.68f));
	Barrel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Barrel"));
	CombatTestUtility::ConfigureShape(Barrel, RootComponent, Cylinder.Object, FVector(40.0f, 0.0f, MuzzleHeight), FVector(0.32f, 0.32f, 0.32f));
	Barrel->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f));
}

void ARangedTestActor::BeginPlay()
{
	Super::BeginPlay();

#if !UE_BUILD_SHIPPING
	Base->SetVectorParameterValueOnMaterials(TEXT("Color"), FVector(0.04f, 0.055f, 0.08f));
	Body->SetVectorParameterValueOnMaterials(TEXT("Color"), FVector(0.12f, 0.18f, 0.26f));
	Barrel->SetVectorParameterValueOnMaterials(TEXT("Color"), FVector(1.0f, 0.19f, 0.02f));
	GetWorldTimerManager().SetTimer(AimTimer, this, &ARangedTestActor::Aim, FireInterval, true, 1.0f);
#endif
}

const AHeroCharacter* ARangedTestActor::GetHeroInRange() const
{
	const AHeroCharacter* HeroCharacter = Cast<AHeroCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!HeroCharacter || FVector::DistSquared2D(GetActorLocation(), HeroCharacter->GetActorLocation()) > FMath::Square(AttackRange))
	{
		return nullptr;
	}

	return HeroCharacter;
}

void ARangedTestActor::Aim()
{
	const AHeroCharacter* HeroCharacter = GetHeroInRange();
	if (!HeroCharacter)
	{
		return;
	}

	// Lock the shot to the telegraphed direction so the player can sidestep it.
	const FVector Origin = GetActorLocation() + FVector::UpVector * MuzzleHeight;
	const FVector Direction = (HeroCharacter->GetActorLocation() - Origin).GetSafeNormal2D();
	if (Direction.IsNearlyZero())
	{
		return;
	}

	SetActorRotation(Direction.Rotation());
	const float Delay = FMath::Min(AimDuration, FireInterval - 0.05f);
	if (Delay <= 0.0f)
	{
		Fire();
		return;
	}

	const float Distance = FVector::Dist2D(Origin, HeroCharacter->GetActorLocation());
	DrawDebugDirectionalArrow(GetWorld(), Origin, Origin + Direction * Distance, 35.0f, FColor::Red, false, Delay, 0, 3.0f);
	GetWorldTimerManager().SetTimer(FireTimer, this, &ARangedTestActor::Fire, Delay, false);
}

void ARangedTestActor::Fire()
{
	if (!GetHeroInRange())
	{
		return;
	}

	const FVector Origin = Barrel->GetComponentLocation() + GetActorForwardVector() * ATestProjectile::ProjectileRadius;
	const float TravelDistance = AttackRange - FVector::Dist2D(GetActorLocation(), Origin);
	if (TravelDistance <= 0.0f)
	{
		return;
	}

	const FTransform Transform(GetActorRotation(), Origin);
	ATestProjectile* Projectile = GetWorld()->SpawnActorDeferred<ATestProjectile>(
		ATestProjectile::StaticClass(), Transform, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Projectile)
	{
		Projectile->InitialLifeSpan = TravelDistance / ProjectileSpeed;
		Projectile->InitializeShot(ProjectileSpeed, AttackPower, bCanParry);
		Projectile->FinishSpawning(Transform);
	}
}
