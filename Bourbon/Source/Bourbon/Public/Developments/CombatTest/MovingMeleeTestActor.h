#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MovingMeleeTestActor.generated.h"

class AHeroCharacter;
class UStaticMeshComponent;

UCLASS()
class BOURBON_API AMovingMeleeTestActor : public AActor
{
	GENERATED_BODY()

public:
	AMovingMeleeTestActor();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	enum class EPhase : uint8
	{
		Chase,
		Windup,
		Thrust,
		Recovery
	};

	void Chase(const AHeroCharacter& HeroCharacter, float DeltaSeconds);
	void Thrust(AHeroCharacter& HeroCharacter, float DeltaSeconds);
	void StartKnockback(const AHeroCharacter& HeroCharacter, const FVector& AttackDirection);
	void UpdateKnockback(float DeltaSeconds);

	UPROPERTY(VisibleAnywhere, Category = "Combat Test")
	TObjectPtr<UStaticMeshComponent> Base;

	UPROPERTY(VisibleAnywhere, Category = "Combat Test")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, Category = "Combat Test")
	TObjectPtr<UStaticMeshComponent> Shaft;

	UPROPERTY(VisibleAnywhere, Category = "Combat Test")
	TObjectPtr<UStaticMeshComponent> Spearhead;

	UPROPERTY(EditAnywhere, Category = "Movement", meta = (ClampMin = "1.0", Units = "cm/s"))
	float ChaseSpeed = 180.0f;

	UPROPERTY(EditAnywhere, Category = "Attack", meta = (ClampMin = "1.0", Units = "cm"))
	float ChargeDistance = 200.0f;

	UPROPERTY(EditAnywhere, Category = "Attack", meta = (ClampMin = "0.1", Units = "s"))
	float WindupDuration = 0.65f;

	UPROPERTY(EditAnywhere, Category = "Attack", meta = (ClampMin = "0.01", Units = "s"))
	float ChargeDuration = 0.2f;

	UPROPERTY(EditAnywhere, Category = "Attack", meta = (ClampMin = "0.1", Units = "s"))
	float RecoveryDuration = 1.3f;

	UPROPERTY(EditAnywhere, Category = "Attack", meta = (ClampMin = "0.0"))
	float AttackPower = 10.0f;

	UPROPERTY(EditAnywhere, Category = "Attack")
	bool bCanParry = true;

	EPhase Phase = EPhase::Chase;
	float TimeRemaining = 0.0f;
	FVector KnockbackVelocity = FVector::ZeroVector;
	float KnockbackTimeRemaining = 0.0f;
};
