#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TestProjectile.generated.h"

class UProjectileMovementComponent;

UCLASS(NotPlaceable, NotBlueprintable, Transient)
class BOURBON_API ATestProjectile : public AActor
{
	GENERATED_BODY()

public:
	static constexpr float ProjectileRadius = 16.0f;

	ATestProjectile();
	void InitializeShot(float Speed, float InAttackPower, bool bInCanParry);

private:
	UFUNCTION()
	void OnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnStopped(const FHitResult& Hit);

	UPROPERTY()
	TObjectPtr<UProjectileMovementComponent> Movement;

	float AttackPower = 0.0f;
	bool bCanParry = false;
};
