#include "Framework/GamePlayerController.h"

#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Character/Hero/HeroCharacter.h"
#include "Camera/PlayerCameraManager.h"
#include "InputAction.h"

void AGamePlayerController::BeginPlay()
{
	Super::BeginPlay();

	UEnhancedInputLocalPlayerSubsystem* InputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());

	if (InputSubsystem && MappingContext)
	{
		InputSubsystem->AddMappingContext(MappingContext, 0);
	}
}

void AGamePlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UEnhancedInputLocalPlayerSubsystem* InputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());

	if (InputSubsystem && MappingContext)
	{
		InputSubsystem->RemoveMappingContext(MappingContext);
	}

	Super::EndPlay(EndPlayReason);
}

void AGamePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent);

	if (!EnhancedInput)
	{
		return;
	}

	if (MoveAction)
	{
		EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AGamePlayerController::OnMove);
		EnhancedInput->BindAction(MoveAction, ETriggerEvent::Completed, this, &AGamePlayerController::OnMove);
		EnhancedInput->BindAction(MoveAction, ETriggerEvent::Canceled, this, &AGamePlayerController::OnMove);
	}

	for (const FAbilityInput& Input : AbilityInputArray)
	{
		if (Input.InputAction && Input.InputTag.IsValid())
		{
			EnhancedInput->BindAction(Input.InputAction, ETriggerEvent::Started, this, &AGamePlayerController::OnAbilityInput, Input.InputTag);
		}
	}
}

// ReSharper disable once CppMemberFunctionMayBeConst
void AGamePlayerController::OnMove(const FInputActionValue& InputValue)
{
	AHeroCharacter* ControlledCharacter = GetPawn<AHeroCharacter>();

	if (!ControlledCharacter || !PlayerCameraManager)
	{
		return;
	}

	const FVector2D Axis = InputValue.Get<FVector2D>();
	const FRotator CameraYaw(0.0f, PlayerCameraManager->GetCameraRotation().Yaw, 0.0f);
	const FVector Direction = CameraYaw.RotateVector(FVector(Axis.Y, Axis.X, 0.0f));

	ControlledCharacter->HandleMoveInput(Direction.GetClampedToMaxSize(1.0));
}

// ReSharper disable once CppMemberFunctionMayBeConst
void AGamePlayerController::OnAbilityInput(const FGameplayTag InputTag)
{
	AHeroCharacter* ControlledCharacter = GetPawn<AHeroCharacter>();

	if (!ControlledCharacter)
	{
		return;
	}

	ControlledCharacter->HandleAbilityInput(InputTag);
}
