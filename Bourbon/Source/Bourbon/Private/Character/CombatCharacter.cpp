#include "Character/CombatCharacter.h"

#include "Abilities/GameplayAbility.h"
#include "AbilitySystemComponent.h"
#include "Data/DataAssets/Config/CombatConfigDataAsset.h"
#include "GameFramework/CharacterMovementComponent.h"

ACombatCharacter::ACombatCharacter()
{
	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
}

void ACombatCharacter::BeginPlay()
{
	Super::BeginPlay();

	AbilitySystemComponent->InitAbilityActorInfo(this, this);

	for (const TSubclassOf<UGameplayAbility>& AbilityClass : CombatAbilityArray)
	{
		GrantAbility(AbilityClass);
	}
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

FGameplayAbilitySpecHandle ACombatCharacter::GrantAbility(TSubclassOf<UGameplayAbility> AbilityClass)
{
	if (!HasAuthority() || !AbilityClass)
	{
		return {};
	}

	if (const FGameplayAbilitySpec* ExistingSpec = AbilitySystemComponent->FindAbilitySpecFromClass(AbilityClass))
	{
		return ExistingSpec->Handle;
	}

	return AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(AbilityClass));
}
