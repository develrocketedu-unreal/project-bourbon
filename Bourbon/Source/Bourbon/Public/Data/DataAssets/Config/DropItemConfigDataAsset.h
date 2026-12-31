#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Enums/GameEnum.h"
#include "DropItemConfigDataAsset.generated.h"

class UInstancedStaticMeshComponent;
class UStaticMesh;

UCLASS(BlueprintType)
class BOURBON_API UDropItemConfigDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	TSubclassOf<UInstancedStaticMeshComponent> GetDropItemComponentClass() const { return DropItemComponentClass; }
	const TMap<EDropItemType, TObjectPtr<UStaticMesh>>& GetStaticMeshMap() const { return StaticMeshMap; }

	float GetCheckInterval() const { return CheckInterval; }
	float GetAttractionSpeed() const { return AttractionSpeed; }
	float GetAttractionAcceleration() const { return AttractionAcceleration; }

private:
	UPROPERTY(EditDefaultsOnly, Category = "Drop Item")
	TSubclassOf<UInstancedStaticMeshComponent> DropItemComponentClass;

	UPROPERTY(EditDefaultsOnly, Category = "Drop Item")
	TMap<EDropItemType, TObjectPtr<UStaticMesh>> StaticMeshMap;

	UPROPERTY(EditDefaultsOnly, Category = "Pickup", meta = (ClampMin = "0.01", Units = "s"))
	float CheckInterval = 0.1f;
	UPROPERTY(EditDefaultsOnly, Category = "Pickup", meta = (ClampMin = "1.0", Units = "cm/s"))
	float AttractionSpeed = 500.0f;
	UPROPERTY(EditDefaultsOnly, Category = "Pickup", meta = (ClampMin = "0.0", Units = "cm/s^2"))
	float AttractionAcceleration = 2500.0f;
};
