#include "Developments/CombatTest/MeleeTestActor.h"

#include "Character/Hero/HeroCharacter.h"
#include "CollisionShape.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Developments/CombatTest/CombatTestUtility.h"
#include "DrawDebugHelpers.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "Utilities/CombatUtility.h"

namespace
{
	const FVector StrikeExtent(80.0f, 55.0f, 45.0f);
	constexpr float RecoveryDuration = 0.25f;
	constexpr float RestPitch = 55.0f;
}

AMeleeTestActor::AMeleeTestActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	Base = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Base"));
	CombatTestUtility::ConfigureShape(Base, RootComponent, Cylinder.Object, FVector(0.0f, 0.0f, 7.0f), FVector(0.94f, 0.94f, 0.14f));
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	CombatTestUtility::ConfigureShape(Body, RootComponent, Cube.Object, FVector(0.0f, 0.0f, 48.0f), FVector(0.58f, 0.58f, 0.68f));

	HammerPivot = CreateDefaultSubobject<USceneComponent>(TEXT("HammerPivot"));
	HammerPivot->SetupAttachment(RootComponent);
	HammerPivot->SetRelativeLocation(FVector(0.0f, 0.0f, 40.0f));
	HammerPivot->SetRelativeRotation(FRotator(RestPitch, 0.0f, 0.0f));
	UStaticMeshComponent* Handle = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Handle"));
	CombatTestUtility::ConfigureShape(Handle, HammerPivot, Cube.Object, FVector(70.0f, 0.0f, 0.0f), FVector(1.4f, 0.12f, 0.12f));
	HammerHead = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HammerHead"));
	CombatTestUtility::ConfigureShape(HammerHead, HammerPivot, Cube.Object, FVector(130.0f, 0.0f, 0.0f), FVector(0.6f, 1.1f, 0.78f));
}

void AMeleeTestActor::BeginPlay()
{
	Super::BeginPlay();

#if !UE_BUILD_SHIPPING
	Base->SetVectorParameterValueOnMaterials(TEXT("Color"), FVector(0.04f, 0.055f, 0.08f));
	Body->SetVectorParameterValueOnMaterials(TEXT("Color"), FVector(0.12f, 0.18f, 0.26f));
	HammerHead->SetVectorParameterValueOnMaterials(TEXT("Color"), FVector(0.02f, 0.52f, 0.72f));
	GetWorldTimerManager().SetTimer(AttackTimer, this, &AMeleeTestActor::PrepareStrike, AttackInterval, true, 1.0f);
#endif
}

void AMeleeTestActor::PrepareStrike()
{
	const AHeroCharacter* HeroCharacter = Cast<AHeroCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!HeroCharacter)
	{
		return;
	}

	const FVector Offset = HeroCharacter->GetActorLocation() - GetActorLocation();
	if (Offset.Size2D() > StrikeExtent.X * 2.0 + HeroCharacter->GetCapsuleComponent()->GetScaledCapsuleRadius())
	{
		return;
	}

	// Keep the telegraphed area fixed even if the hero moves away.
	SetActorRotation(Offset.GetSafeNormal2D().Rotation());
	TimeUntilStrike = FMath::Min(WindupDuration, AttackInterval - RecoveryDuration);
	const FVector Center = GetActorLocation() + GetActorForwardVector() * StrikeExtent.X;
	DrawDebugBox(GetWorld(), Center + FVector::UpVector * 3.0, FVector(StrikeExtent.X, StrikeExtent.Y, 1.0), GetActorQuat(), FColor::Red, false, TimeUntilStrike, 0, 3.0f);
	HammerHead->SetVectorParameterValueOnMaterials(TEXT("Color"), FVector(1.0f, 0.04f, 0.01f));
	SetActorTickEnabled(true);
}

void AMeleeTestActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float PreviousTime = TimeUntilStrike;
	TimeUntilStrike -= DeltaSeconds;
	if (TimeUntilStrike > 0.0f)
	{
		const float Pitch = 85.0f * FMath::Clamp(TimeUntilStrike / 0.12f, 0.0f, 1.0f);
		HammerPivot->SetRelativeRotation(FRotator(Pitch, 0.0f, 0.0f));
		return;
	}

	if (PreviousTime > 0.0f)
	{
		Strike();
	}

	const float Recovery = FMath::Min(-TimeUntilStrike / RecoveryDuration, 1.0f);
	HammerPivot->SetRelativeRotation(FRotator(RestPitch * Recovery, 0.0f, 0.0f));
	if (Recovery >= 1.0f)
	{
		HammerHead->SetVectorParameterValueOnMaterials(TEXT("Color"), FVector(0.02f, 0.52f, 0.72f));
		SetActorTickEnabled(false);
	}
}

void AMeleeTestActor::Strike()
{
	AHeroCharacter* HeroCharacter = Cast<AHeroCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!HeroCharacter)
	{
		return;
	}

	const FVector Center = GetActorLocation() + GetActorForwardVector() * StrikeExtent.X + FVector::UpVector * StrikeExtent.Z;
	const FCollisionShape StrikeShape = FCollisionShape::MakeBox(StrikeExtent);
	if (!HeroCharacter->GetCapsuleComponent()->OverlapComponent(Center, GetActorQuat(), StrikeShape))
	{
		return;
	}

	const FCombatHitContext HitContext(FCombatUnit(this), FCombatUnit(HeroCharacter), AttackPower, GetActorForwardVector(), bCanParry);
	CombatTestUtility::ShowHitResult(*HeroCharacter, CombatUtility::ResolveHit(GetWorld(), HitContext), TEXT("MeleeTestActor"));
}
