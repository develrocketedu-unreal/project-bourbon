#include "Developments/ExperienceTest/ExperienceTestActor.h"

#include "Character/Hero/HeroCharacter.h"
#include "Engine/World.h"
#include "Logic/DropItem/DropItemSubsystem.h"
#include "TimerManager.h"
#include "Utilities/GameInstanceUtility.h"

void AExperienceTestActor::BeginPlay()
{
	Super::BeginPlay();

#if !UE_BUILD_SHIPPING
	GetWorldTimerManager().SetTimer(SpawnTimer, this, &AExperienceTestActor::SpawnPickups, SpawnInterval, true);
#endif
}

void AExperienceTestActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(SpawnTimer);
	Super::EndPlay(EndPlayReason);
}

void AExperienceTestActor::SpawnPickups()
{
	UWorld* World = GetWorld();
	UDropItemSubsystem* DropItemSubsystem = UDropItemSubsystem::Get(World);
	if (!DropItemSubsystem)
	{
		return;
	}

	const int32 Count = FMath::Min(SpawnCount, MaxPickupCount - DropItemSubsystem->GetPickupCount());
	if (Count <= 0)
	{
		return;
	}

	const AHeroCharacter* HeroCharacter = GameInstanceUtility::GetHeroCharacter(World);
	if (!HeroCharacter)
	{
		return;
	}

	const FVector Center = HeroCharacter->GetActorLocation();
	const FVector TraceOffset = FVector::DownVector * HeroCharacter->GetSimpleCollisionHalfHeight() * 2.0f;
	const FCollisionObjectQueryParams GroundQuery(ECC_WorldStatic);
	// Retry off-floor samples near the preview edges without looping indefinitely.
	constexpr int32 MaxAttemptsPerPickup = 16;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		for (int32 Attempt = 0; Attempt < MaxAttemptsPerPickup; ++Attempt)
		{
			const FVector Start = Center + FVector(FMath::RandPointInCircle(SpawnRadius), 0.0f);
			FHitResult Hit;
			if (World->LineTraceSingleByObjectType(Hit, Start, Start + TraceOffset, GroundQuery))
			{
				DropItemSubsystem->DropItem(Hit.ImpactPoint, EDropItemType::Experience, ExperiencePerPickup);
				break;
			}
		}
	}
}
