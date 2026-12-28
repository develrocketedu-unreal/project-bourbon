#include "Framework/GamePlayerController.h"

#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Character/Hero/HeroCharacter.h"
#include "Camera/PlayerCameraManager.h"
#include "InputAction.h"
#include "InputMappingContext.h"

void AGamePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(InputComponent);
	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());

	if (!Input || !Subsystem || !CharacterMappingContext || !MoveAction)
	{
		return;
	}

	Subsystem->AddMappingContext(CharacterMappingContext, 0);
	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ThisClass::Move);
}

void AGamePlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());

	if (Subsystem && CharacterMappingContext && MoveAction)
	{
		Subsystem->RemoveMappingContext(CharacterMappingContext);
	}

	Super::EndPlay(EndPlayReason);
}

// ReSharper disable once CppMemberFunctionMayBeConst
void AGamePlayerController::Move(const FInputActionValue& InputValue)
{
	AHeroCharacter* ControlledCharacter = GetPawn<AHeroCharacter>();

	if (!ControlledCharacter || !PlayerCameraManager)
	{
		return;
	}

	const FVector2D Axis = InputValue.Get<FVector2D>();
	const FRotator CameraYaw(0.0f, PlayerCameraManager->GetCameraRotation().Yaw, 0.0f);
	const FVector Direction = CameraYaw.RotateVector(FVector(Axis.Y, Axis.X, 0.0f));

	ControlledCharacter->AddMovementInput(Direction.GetClampedToMaxSize(1.0));
}
