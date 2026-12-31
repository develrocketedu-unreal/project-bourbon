#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ExperienceTestActor.generated.h"

UCLASS()
class BOURBON_API AExperienceTestActor : public AActor
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void SpawnPickups();

	UPROPERTY(EditAnywhere, Category = "Experience Test", meta = (ClampMin = "0.01", Units = "s"))
	float SpawnInterval = 1.0f;

	UPROPERTY(EditAnywhere, Category = "Experience Test", meta = (ClampMin = "1"))
	int32 SpawnCount = 10;

	UPROPERTY(EditAnywhere, Category = "Experience Test", meta = (ClampMin = "0.0", Units = "cm"))
	float SpawnRadius = 1000.0f;

	UPROPERTY(EditAnywhere, Category = "Experience Test", meta = (ClampMin = "1"))
	int32 ExperiencePerPickup = 1;

	UPROPERTY(EditAnywhere, Category = "Experience Test", meta = (ClampMin = "1"))
	int32 MaxPickupCount = 300;

	FTimerHandle SpawnTimer;
};
