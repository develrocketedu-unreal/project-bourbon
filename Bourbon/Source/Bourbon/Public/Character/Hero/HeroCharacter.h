#pragma once

#include "CoreMinimal.h"
#include "Character/BaseCharacter.h"
#include "HeroCharacter.generated.h"

UCLASS(Abstract)
class BOURBON_API AHeroCharacter : public ABaseCharacter
{
	GENERATED_BODY()

public:
	void HandleMoveInput(const FVector& MoveDirection);

private:
	bool CanMove() const;
};
