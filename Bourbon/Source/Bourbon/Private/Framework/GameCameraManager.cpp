#include "Framework/GameCameraManager.h"

#include "Character/Hero/HeroCharacter.h"

void AGameCameraManager::UpdateViewTargetInternal(FTViewTarget& OutViewTarget, const float DeltaTime)
{
	const AHeroCharacter* Hero = Cast<AHeroCharacter>(OutViewTarget.Target);

	if (!Hero)
	{
		Super::UpdateViewTargetInternal(OutViewTarget, DeltaTime);

		return;
	}

	OutViewTarget.POV.Rotation = ViewRotation;
	OutViewTarget.POV.Location = Hero->GetActorLocation() - ViewRotation.Vector() * ViewDistance;
	OutViewTarget.POV.FOV = 55.0f;
}
