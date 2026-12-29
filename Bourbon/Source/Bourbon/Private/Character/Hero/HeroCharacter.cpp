#include "Character/Hero/HeroCharacter.h"

#include "AbilitySystemComponent.h"
#include "Combat/Tags/CombatGameplayTags.h"
#include "GameFramework/CharacterMovementComponent.h"

void AHeroCharacter::BeginPlay()
{
	Super::BeginPlay();

	for (const auto& [InputTag, AbilityClass] : InputAbilityMap)
	{
		if (!InputTag.IsValid())
		{
			continue;
		}

		const FGameplayAbilitySpecHandle Handle = GrantAbility(AbilityClass);
		if (Handle.IsValid())
		{
			AbilityHandleMap.Add(InputTag, Handle);
		}
	}
}

void AHeroCharacter::HandleMoveInput(const FVector& MoveDirection)
{
	MoveInputDirection = MoveDirection;

	if (!CanMove())
	{
		return;
	}

	AddMovementInput(MoveDirection);
}

void AHeroCharacter::HandleAbilityInput(FGameplayTag InputTag)
{
	if (const FGameplayAbilitySpecHandle* Handle = AbilityHandleMap.Find(InputTag))
	{
		GetAbilitySystemComponent()->TryActivateAbility(*Handle);
	}
}

bool AHeroCharacter::CanMove() const
{
	const UCharacterMovementComponent* Movement = GetCharacterMovement();

	return Movement && Movement->MovementMode != MOVE_None && !IsMoveInputIgnored()
		&& !GetAbilitySystemComponent()->HasMatchingGameplayTag(CombatGameplayTags::Block_Move);
}
