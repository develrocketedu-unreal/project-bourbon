#pragma once

#include "CoreMinimal.h"
#include "Camera/PlayerCameraManager.h"
#include "GameCameraManager.generated.h"

UCLASS()
class BOURBON_API AGameCameraManager : public APlayerCameraManager
{
	GENERATED_BODY()

protected:
	virtual void UpdateViewTargetInternal(FTViewTarget& OutViewTarget, const float DeltaTime) override;

private:
	UPROPERTY(EditDefaultsOnly, Category = "Quarter View")
	FRotator ViewRotation = FRotator(-50.0f, 45.0f, 0.0f);

	UPROPERTY(EditDefaultsOnly, Category = "Quarter View", meta = (ClampMin = "1.0", Units = "cm"))
	float ViewDistance = 1050.0f;
};
