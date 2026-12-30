#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RangedTestActor.generated.h"

class AHeroCharacter;
class UStaticMeshComponent;

UCLASS()
class BOURBON_API ARangedTestActor : public AActor
{
	GENERATED_BODY()

public:
	ARangedTestActor();

protected:
	virtual void BeginPlay() override;

private:
	const AHeroCharacter* GetHeroInRange() const;
	void Aim();
	void Fire();

	UPROPERTY(VisibleAnywhere, Category = "Combat Test")
	TObjectPtr<UStaticMeshComponent> Base;

	UPROPERTY(VisibleAnywhere, Category = "Combat Test")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, Category = "Combat Test")
	TObjectPtr<UStaticMeshComponent> Barrel;

	UPROPERTY(EditAnywhere, Category = "Attack", meta = (ClampMin = "0.0", Units = "cm"))
	float AttackRange = 400.0f;

	UPROPERTY(EditAnywhere, Category = "Attack", meta = (ClampMin = "0.2", Units = "s"))
	float FireInterval = 2.5f;

	UPROPERTY(EditAnywhere, Category = "Attack", meta = (ClampMin = "0.0", Units = "s"))
	float AimDuration = 0.5f;

	UPROPERTY(EditAnywhere, Category = "Attack", meta = (ClampMin = "1.0", Units = "cm/s"))
	float ProjectileSpeed = 500.0f;

	UPROPERTY(EditAnywhere, Category = "Attack", meta = (ClampMin = "0.0"))
	float AttackPower = 10.0f;

	UPROPERTY(EditAnywhere, Category = "Attack")
	bool bCanParry = true;

	FTimerHandle AimTimer;
	FTimerHandle FireTimer;
};
