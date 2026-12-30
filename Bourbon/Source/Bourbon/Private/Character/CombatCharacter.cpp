#include "Character/CombatCharacter.h"

#include "Abilities/GameplayAbility.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimInstance.h"
#include "Combat/Attributes/CombatAttributeSet.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Data/DataAssets/Config/CombatConfigDataAsset.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"

ACombatCharacter::ACombatCharacter()
{
	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	CombatAttributeSet = CreateDefaultSubobject<UCombatAttributeSet>(TEXT("CombatAttributeSet"));
}

void ACombatCharacter::BeginPlay()
{
	Super::BeginPlay();

	AbilitySystemComponent->InitAbilityActorInfo(this, this);
}

void ACombatCharacter::InitializeCombatAttributes(const UCombatConfigDataAsset& ConfigDataAsset) const
{
	AbilitySystemComponent->SetNumericAttributeBase(UCombatAttributeSet::GetMaxHealthAttribute(), ConfigDataAsset.GetMaxHealth());
	AbilitySystemComponent->SetNumericAttributeBase(UCombatAttributeSet::GetAttackPowerAttribute(), ConfigDataAsset.GetAttackPower());
	AbilitySystemComponent->SetNumericAttributeBase(UCombatAttributeSet::GetDefenseAttribute(), ConfigDataAsset.GetDefense());

	AbilitySystemComponent->SetNumericAttributeBase(UCombatAttributeSet::GetHealthAttribute(), CombatAttributeSet->GetMaxHealth());
}

void ACombatCharacter::ApplyCombatForm(const FCombatConfigInfo& ConfigInfo)
{
	GetCapsuleComponent()->SetCapsuleSize(ConfigInfo.GetCapsuleRadius(), ConfigInfo.GetCapsuleHalfHeight());

	ApplyMeshData(ConfigInfo);
	ApplyMovementData(ConfigInfo);

	for (const FGameplayAbilitySpecHandle AbilitySpecHandle : ConfigAbilityHandleArray)
	{
		AbilitySystemComponent->ClearAbility(AbilitySpecHandle);
	}

	ConfigAbilityHandleArray.Reset();

	for (const TSubclassOf<UGameplayAbility>& AbilityClass : ConfigInfo.GetCombatAbilityArray())
	{
		RegisterConfigAbility(AbilityClass);
	}
}

void ACombatCharacter::ApplyMeshData(const FCombatConfigInfo& ConfigInfo)
{
	USkeletalMeshComponent* MeshComponent = GetMesh();

	MeshComponent->SetSkeletalMesh(ConfigInfo.GetSkeletalMesh());
	MeshComponent->SetRelativeLocation(FVector(0.0f, 0.0f, -GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));
	MeshComponent->SetAnimInstanceClass(ConfigInfo.GetAnimInstanceClass());

	CacheInitialMeshOffset(MeshComponent->GetRelativeLocation(), MeshComponent->GetRelativeRotation());
}

void ACombatCharacter::ApplyMovementData(const FCombatConfigInfo& ConfigInfo) const
{
	UCharacterMovementComponent* Movement = GetCharacterMovement();

	Movement->MaxWalkSpeed = ConfigInfo.GetMaxWalkSpeed();
	Movement->MaxAcceleration = ConfigInfo.GetMaxAcceleration();
	Movement->BrakingDecelerationWalking = ConfigInfo.GetBrakingDecelerationWalking();
	Movement->RotationRate.Yaw = ConfigInfo.GetRotationRate();
	Movement->MaxStepHeight = ConfigInfo.GetMaxStepHeight();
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
