#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CombatTestEnemy.generated.h"

class UStaticMeshComponent;

UCLASS(Abstract)
class BOURBON_API ACombatTestEnemy : public AActor
{
	GENERATED_BODY()

public:
	ACombatTestEnemy();

	DECLARE_EVENT_OneParam(ACombatTestEnemy, FOnDefeated, const FVector&)
	FOnDefeated& OnDefeated() { return DefeatedEvent; }

	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

protected:
	virtual void BeginPlay() override;

	static constexpr ECollisionChannel MonsterChannel = ECC_GameTraceChannel1;

	UPROPERTY(VisibleAnywhere, Category = "Combat Test")
	TObjectPtr<UStaticMeshComponent> Body;

private:
	UPROPERTY(EditAnywhere, Category = "Combat Test", meta = (ClampMin = "1.0"))
	float Health = 100.0f;

	UPROPERTY(EditAnywhere, Category = "Combat Test", meta = (ClampMin = "0"))
	int32 DropExperience = 1;

	FOnDefeated DefeatedEvent;
};
