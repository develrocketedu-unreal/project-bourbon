#pragma once

#include "CoreMinimal.h"
#include "Enums/GameEnum.h"
#include "InstanceDataTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "Utilities/SubsystemGetter.h"
#include "DropItemSubsystem.generated.h"

class UInstancedStaticMeshComponent;

UCLASS()
class BOURBON_API UDropItemSubsystem final : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	SUBSYSTEM_GETTER()

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	void DropItem(const FVector& Location, EDropItemType ItemType, int32 Amount);

	int32 GetPickupCount() const { return WaitingPickupArray.Num() + AttractingPickupArray.Num(); }

	virtual bool IsTickable() const override { return !AttractingPickupArray.IsEmpty(); }
	virtual void Tick(float DeltaTime) override;

	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;

private:
	struct FDropItem
	{
		EDropItemType ItemType;
		// Owned by DropItemComponentMap until all pickups are cleared.
		UInstancedStaticMeshComponent* Component;
		FPrimitiveInstanceId InstanceId;
		FVector Location;
		int32 Amount;
		float Speed;
	};

	void CheckPickupRange();

	UPROPERTY(Transient)
	TMap<EDropItemType, TObjectPtr<UInstancedStaticMeshComponent>> DropItemComponentMap;

	TArray<FDropItem> WaitingPickupArray;
	TArray<FDropItem> AttractingPickupArray;

	float CheckInterval = 0.0f;
	float AttractionSpeed = 0.0f;
	float AttractionAcceleration = 0.0f;

	FTimerHandle PickupCheckTimerEvent;
};
