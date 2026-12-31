#include "Developments/CombatTest/CombatTestEnemy.h"

#include "Components/StaticMeshComponent.h"
#include "Logic/DropItem/DropItemSubsystem.h"
#include "Utilities/KzLog.h"

ACombatTestEnemy::ACombatTestEnemy()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
}

void ACombatTestEnemy::BeginPlay()
{
	Super::BeginPlay();

#if !UE_BUILD_SHIPPING
	// Only monster object queries should detect the body. Pawns and projectiles pass through.
	Body->SetCollisionObjectType(MonsterChannel);
	Body->SetCollisionResponseToAllChannels(ECR_Ignore);
	Body->SetCollisionEnabled(ECollisionEnabled::QueryOnly);

	UDropItemSubsystem* DropItemSubsystem = UDropItemSubsystem::Get(GetWorld());
	if (!DropItemSubsystem)
	{
		return;
	}

	OnDefeated().AddUObject(DropItemSubsystem, &UDropItemSubsystem::DropItem, EDropItemType::Experience, DropExperience);
#endif
}

float ACombatTestEnemy::TakeDamage(const float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (Health <= 0.0f || DamageAmount <= 0.0f || IsActorBeingDestroyed())
	{
		return 0.0f;
	}

	const float Damage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	Health = FMath::Max(0.0f, Health - Damage);
	if (FMath::IsNearlyZero(Health, KINDA_SMALL_NUMBER))
	{
		Health = 0.0f;
	}

	KzLog::LogInfo(TEXT("Combat test damage - Target=%s, Damage=%.2f, Health=%.2f"), *GetName(), Damage, Health);
	if (Health == 0.0f)
	{
		const FVector Location = GetActorLocation();
		SetActorEnableCollision(false);
		DefeatedEvent.Broadcast(Location);
		KzLog::LogInfo(TEXT("Combat test defeat - Target=%s, Location=%s"), *GetName(), *Location.ToString());
		Destroy();
	}

	return Damage;
}
