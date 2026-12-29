#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MeleeTestActor.generated.h"

class UStaticMeshComponent;

UCLASS()
class BOURBON_API AMeleeTestActor : public AActor
{
	GENERATED_BODY()

public:
	AMeleeTestActor();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	void PrepareStrike();
	void Strike();

	UPROPERTY(VisibleAnywhere, Category = "Combat Test")
	TObjectPtr<UStaticMeshComponent> Base;

	UPROPERTY(VisibleAnywhere, Category = "Combat Test")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, Category = "Combat Test")
	TObjectPtr<USceneComponent> HammerPivot;

	UPROPERTY(VisibleAnywhere, Category = "Combat Test")
	TObjectPtr<UStaticMeshComponent> HammerHead;

	UPROPERTY(EditAnywhere, Category = "Attack", meta = (ClampMin = "0.5", Units = "s"))
	float AttackInterval = 2.5f;

	UPROPERTY(EditAnywhere, Category = "Attack", meta = (ClampMin = "0.1", Units = "s"))
	float WindupDuration = 0.6f;

	UPROPERTY(EditAnywhere, Category = "Attack", meta = (ClampMin = "0.0"))
	float AttackPower = 10.0f;

	UPROPERTY(EditAnywhere, Category = "Attack")
	bool bCanParry = true;

	FTimerHandle AttackTimer;
	float TimeUntilStrike = 0.0f;
};
