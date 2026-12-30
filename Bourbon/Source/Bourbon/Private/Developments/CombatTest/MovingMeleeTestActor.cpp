#include "Developments/CombatTest/MovingMeleeTestActor.h"

#include "Character/Hero/HeroCharacter.h"
#include "CollisionShape.h"
#include "Combat/Attributes/HeroAttributeSet.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Developments/CombatTest/CombatTestUtility.h"
#include "DrawDebugHelpers.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"
#include "Utilities/CombatUtility.h"
#include "Utilities/GameInstanceUtility.h"
#include "Utilities/KzLog.h"

namespace
{
	constexpr float SpearReach = 100.0f;
	constexpr float ThrustHalfWidth = 18.0f;
	constexpr float SpearHeight = 40.0f;
	constexpr float BodyRadius = 27.0f;
	const FVector ReadyColor(1.0f, 0.62f, 0.04f);
}

AMovingMeleeTestActor::AMovingMeleeTestActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));

	Base = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Base"));
	CombatTestUtility::ConfigureShape(Base, RootComponent, Cylinder.Object, FVector(0.0f, 0.0f, 7.0f), FVector(0.8f, 0.8f, 0.14f));
	CombatTestUtility::ConfigureShape(Body, RootComponent, Cylinder.Object, FVector(0.0f, 0.0f, 46.0f), FVector(BodyRadius / 50.0f, BodyRadius / 50.0f, 0.64f));

	Shaft = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shaft"));
	CombatTestUtility::ConfigureShape(Shaft, RootComponent, Cylinder.Object, FVector(20.0f, 0.0f, SpearHeight), FVector(0.1f, 0.1f, 1.0f));
	Shaft->SetRelativeRotation(FRotator(-90.0f, 0.0f, 0.0f));
	Spearhead = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Spearhead"));
	CombatTestUtility::ConfigureShape(Spearhead, RootComponent, Cone.Object, FVector(85.0f, 0.0f, SpearHeight), FVector(0.32f, 0.32f, 0.3f));
	Spearhead->SetRelativeRotation(FRotator(-90.0f, 0.0f, 0.0f));
}

void AMovingMeleeTestActor::BeginPlay()
{
	Super::BeginPlay();

#if !UE_BUILD_SHIPPING
	Base->SetVectorParameterValueOnMaterials(TEXT("Color"), FVector(0.04f, 0.055f, 0.08f));
	Body->SetVectorParameterValueOnMaterials(TEXT("Color"), FVector(0.34f, 0.09f, 0.65f));
	Shaft->SetVectorParameterValueOnMaterials(TEXT("Color"), FVector(0.28f, 0.32f, 0.42f));
	Spearhead->SetVectorParameterValueOnMaterials(TEXT("Color"), ReadyColor);
	SetActorTickEnabled(true);
#endif
}

void AMovingMeleeTestActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AHeroCharacter* HeroCharacter = GameInstanceUtility::GetHeroCharacter(GetWorld(), false);
	if (!HeroCharacter)
	{
		return;
	}

	switch (Phase)
	{
	case EPhase::Chase:
		Chase(*HeroCharacter, DeltaSeconds);
		break;
	case EPhase::Windup:
	{
		TimeRemaining -= DeltaSeconds;
		const float Pullback = TimeRemaining > 0.0f ? 40.0f * (1.0f - TimeRemaining / WindupDuration) : 0.0f;
		Shaft->SetRelativeLocation(FVector(20.0f - Pullback, 0.0f, SpearHeight));
		Spearhead->SetRelativeLocation(FVector(85.0f - Pullback, 0.0f, SpearHeight));
		if (TimeRemaining <= 0.0f)
		{
			Phase = EPhase::Thrust;
			TimeRemaining = ChargeDuration;
		}
		break;
	}
	case EPhase::Thrust:
		Thrust(*HeroCharacter, DeltaSeconds);
		break;
	case EPhase::Recovery:
		TimeRemaining -= DeltaSeconds;
		if (TimeRemaining <= 0.0f && KnockbackTimeRemaining <= 0.0f)
		{
			Phase = EPhase::Chase;
			Spearhead->SetVectorParameterValueOnMaterials(TEXT("Color"), ReadyColor);
		}
		break;
	}

	if (KnockbackTimeRemaining > 0.0f)
	{
		UpdateKnockback(DeltaSeconds);
	}
}

void AMovingMeleeTestActor::Chase(const AHeroCharacter& HeroCharacter, const float DeltaSeconds)
{
	const FVector Offset = HeroCharacter.GetActorLocation() - GetActorLocation();
	const FVector Direction = Offset.GetSafeNormal2D();
	if (!Direction.IsNearlyZero())
	{
		SetActorRotation(Direction.Rotation());
	}

	const float Range = ChargeDistance + SpearReach;
	const float Gap = Offset.Size2D() - Range;
	if (Gap > UE_KINDA_SMALL_NUMBER)
	{
		AddActorWorldOffset(Direction * FMath::Min(Gap, ChaseSpeed * DeltaSeconds));
		return;
	}

	// Only chase updates the facing direction. The entire thrust follows the warning.
	Phase = EPhase::Windup;
	TimeRemaining = WindupDuration;
	Spearhead->SetVectorParameterValueOnMaterials(TEXT("Color"), FVector(1.0f, 0.04f, 0.01f));
	const FVector Start = GetActorLocation() + FVector::UpVector * 3.0f;
	const FVector Path = GetActorForwardVector() * Range;
	DrawDebugBox(GetWorld(), Start + Path * 0.5f, FVector(Range * 0.5f, ThrustHalfWidth, 1.0f), GetActorQuat(), FColor::Red, false, WindupDuration, 0, 3.0f);
	DrawDebugDirectionalArrow(GetWorld(), Start, Start + Path, 32.0f, FColor::Red, false, WindupDuration, 0, 2.0f);
}

void AMovingMeleeTestActor::Thrust(AHeroCharacter& HeroCharacter, const float DeltaSeconds)
{
	const float Step = ChargeDistance * FMath::Min(TimeRemaining, DeltaSeconds) / ChargeDuration;
	const FVector Direction = GetActorForwardVector();
	const FVector Start = GetActorLocation();
	TimeRemaining -= DeltaSeconds;

	// Cover the full distance swept by the spear between frames.
	const float HalfLength = (Step + SpearReach) * 0.5f;
	const FVector Center = Start + Direction * HalfLength + FVector::UpVector * SpearHeight;
	const FCollisionShape Shape = FCollisionShape::MakeBox(FVector(HalfLength, ThrustHalfWidth, 24.0f));
	const UCapsuleComponent* Target = HeroCharacter.GetCapsuleComponent();
	if (Target->OverlapComponent(Center, GetActorQuat(), Shape))
	{
		const double Gap = FVector::DotProduct(Target->GetComponentLocation() - Start, Direction) - SpearReach;
		AddActorWorldOffset(Direction * FMath::Clamp(Gap, 0.0, static_cast<double>(Step)));
		const FCombatHitContext HitContext(FCombatUnit(this), FCombatUnit(&HeroCharacter), AttackPower, Direction, bCanParry);
		const FCombatHitResult HitResult = CombatUtility::ResolveHit(GetWorld(), HitContext);
		if (HitResult.GetHitType() == ECombatHitType::Parry)
		{
			StartKnockback(HeroCharacter, Direction);
		}

		CombatTestUtility::ShowHitResult(HeroCharacter, HitResult, TEXT("MovingMeleeTestActor"));
	}
	else
	{
		AddActorWorldOffset(Direction * Step);
		if (TimeRemaining > 0.0f)
		{
			return;
		}
	}

	Phase = EPhase::Recovery;
	TimeRemaining = RecoveryDuration;
	Spearhead->SetVectorParameterValueOnMaterials(TEXT("Color"), FVector(0.22f, 0.25f, 0.32f));
}

void AMovingMeleeTestActor::StartKnockback(const AHeroCharacter& HeroCharacter, const FVector& AttackDirection)
{
	const UHeroAttributeSet* Attributes = HeroCharacter.GetHeroAttributeSet();
	if (!Attributes)
	{
		KzLog::LogError(TEXT("Cannot start knockback. HeroAttributeSet is missing on %s."), *HeroCharacter.GetName());
		return;
	}

	const float Distance = Attributes->GetParryKnockbackDistance();
	const float Duration = Attributes->GetParryKnockbackDuration();
	if (Distance <= 0.0f || Duration <= 0.0f)
	{
		return;
	}

	KnockbackVelocity = -AttackDirection.GetSafeNormal2D() * (Distance / Duration);
	KnockbackTimeRemaining = Duration;
}

void AMovingMeleeTestActor::UpdateKnockback(const float DeltaSeconds)
{
	const float Step = FMath::Min(DeltaSeconds, KnockbackTimeRemaining);
	KnockbackTimeRemaining -= Step;

	const FVector Start = Body->GetComponentLocation();
	const FVector Delta = KnockbackVelocity * Step;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(Knockback), false, this);
	const FCollisionShape Shape = FCollisionShape::MakeSphere(BodyRadius * GetActorScale3D().GetAbsMax());
	TArray<FHitResult> HitArray;
	GetWorld()->SweepMultiByObjectType(HitArray, Start, Start + Delta, FQuat::Identity, FCollisionObjectQueryParams(MonsterChannel), Shape, Params);

	ACombatTestEnemy* FirstEnemy = nullptr;
	float HitTime = 1.0f;
	for (const FHitResult& Hit : HitArray)
	{
		ACombatTestEnemy* Enemy = Cast<ACombatTestEnemy>(Hit.GetActor());
		if (IsValid(Enemy) && (!FirstEnemy || Hit.Time < HitTime))
		{
			FirstEnemy = Enemy;
			HitTime = Hit.Time;
		}
	}

	AddActorWorldOffset(Delta * HitTime);
	if (!FirstEnemy)
	{
		return;
	}

	KnockbackTimeRemaining = 0.0f;
	if (AMovingMeleeTestActor* MovingEnemy = Cast<AMovingMeleeTestActor>(FirstEnemy))
	{
		// Two incoming knockbacks share a single impact.
		MovingEnemy->KnockbackTimeRemaining = 0.0f;
	}

	CombatUtility::ResolveKnockbackCollision(FCombatUnit(this), FCombatUnit(FirstEnemy), KnockbackVelocity.Size());
}
