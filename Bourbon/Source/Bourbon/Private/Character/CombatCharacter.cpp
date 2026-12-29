#include "Character/CombatCharacter.h"

#include "Abilities/GameplayAbility.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimInstance.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Data/DataAssets/Config/CombatConfigDataAsset.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"

ACombatCharacter::ACombatCharacter()
{
	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
}

void ACombatCharacter::BeginPlay()
{
	Super::BeginPlay();

	AbilitySystemComponent->InitAbilityActorInfo(this, this);
}

void ACombatCharacter::ApplyCombatConfig(const UCombatConfigDataAsset& ConfigDataAsset)
{
	GetCapsuleComponent()->SetCapsuleSize(ConfigDataAsset.GetCapsuleRadius(), ConfigDataAsset.GetCapsuleHalfHeight());

	ApplyMeshData(ConfigDataAsset);
	ApplyMovementData(ConfigDataAsset);

	for (const FGameplayAbilitySpecHandle AbilitySpecHandle : ConfigAbilityHandleArray)
	{
		AbilitySystemComponent->ClearAbility(AbilitySpecHandle);
	}

	ConfigAbilityHandleArray.Reset();

	for (const TSubclassOf<UGameplayAbility>& AbilityClass : ConfigDataAsset.GetCombatAbilityArray())
	{
		RegisterConfigAbility(AbilityClass);
	}
}

void ACombatCharacter::ApplyMeshData(const UCombatConfigDataAsset& ConfigDataAsset)
{
	USkeletalMeshComponent* MeshComponent = GetMesh();

	MeshComponent->SetSkeletalMesh(ConfigDataAsset.GetSkeletalMesh());
	MeshComponent->SetRelativeLocation(FVector(0.0f, 0.0f, -GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));
	MeshComponent->SetAnimInstanceClass(ConfigDataAsset.GetAnimInstanceClass());

	CacheInitialMeshOffset(MeshComponent->GetRelativeLocation(), MeshComponent->GetRelativeRotation());
}

void ACombatCharacter::ApplyMovementData(const UCombatConfigDataAsset& ConfigDataAsset) const
{
	UCharacterMovementComponent* Movement = GetCharacterMovement();

	Movement->MaxWalkSpeed = ConfigDataAsset.GetMaxWalkSpeed();
	Movement->MaxAcceleration = ConfigDataAsset.GetMaxAcceleration();
	Movement->BrakingDecelerationWalking = ConfigDataAsset.GetBrakingDecelerationWalking();
	Movement->RotationRate.Yaw = ConfigDataAsset.GetRotationRate();
	Movement->MaxStepHeight = ConfigDataAsset.GetMaxStepHeight();
}

FGameplayAbilitySpecHandle ACombatCharacter::RegisterConfigAbility(const TSubclassOf<UGameplayAbility> AbilityClass)
{
	if (!HasAuthority() || !AbilityClass)
	{
		return {};
	}

	if (const FGameplayAbilitySpec* ExistingSpec = AbilitySystemComponent->FindAbilitySpecFromClass(AbilityClass))
	{
		return ExistingSpec->Handle;
	}

	const FGameplayAbilitySpecHandle AbilitySpecHandle = AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(AbilityClass));

	if (AbilitySpecHandle.IsValid())
	{
		ConfigAbilityHandleArray.Add(AbilitySpecHandle);
	}

	return AbilitySpecHandle;
}
