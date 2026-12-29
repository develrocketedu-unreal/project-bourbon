#include "Character/CombatCharacter.h"

#include "Abilities/GameplayAbility.h"
#include "AbilitySystemComponent.h"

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
