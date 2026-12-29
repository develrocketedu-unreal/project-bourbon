#include "Character/GameAnimInstance.h"

#include "GameFramework/Pawn.h"

void UGameAnimInstance::NativeUpdateAnimation(const float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	const APawn* Pawn = TryGetPawnOwner();

	bIsMoving = Pawn && Pawn->GetVelocity().SizeSquared2D() > 1.0f;
}
