#include "Character/Hero/HeroCharacter.h"

#include "GameFramework/CharacterMovementComponent.h"

void AHeroCharacter::HandleMoveInput(const FVector& MoveDirection)
{
	if (!CanMove())
	{
		return;
	}

	AddMovementInput(MoveDirection);
}

bool AHeroCharacter::CanMove() const
{
	const UCharacterMovementComponent* Movement = GetCharacterMovement();

	return Movement && Movement->MovementMode != MOVE_None && !IsMoveInputIgnored();
}
