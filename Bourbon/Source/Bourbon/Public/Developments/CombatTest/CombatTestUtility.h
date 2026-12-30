#pragma once

#include "CoreMinimal.h"

class AHeroCharacter;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;
struct FCombatHitResult;

namespace CombatTestUtility
{
	BOURBON_API void ConfigureShape(UStaticMeshComponent* Mesh, USceneComponent* Parent, UStaticMesh* Shape, FVector Location, FVector Scale);
	BOURBON_API void ShowHitResult(const AHeroCharacter& HeroCharacter, const FCombatHitResult& Result, const TCHAR* Source);
}
