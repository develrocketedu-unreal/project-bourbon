#include "Character/Hero/HeroCharacter.h"

#include "AbilitySystemComponent.h"
#include "Combat/Attributes/HeroAttributeSet.h"
#include "Combat/Tags/CombatGameplayTags.h"
#include "Data/DataAssets/ConfigRegistryDataAsset.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Utilities/GameInstanceUtility.h"
#include "Utilities/KzLog.h"

void AHeroCharacter::BeginPlay()
{
	Super::BeginPlay();

	GetAbilitySystemComponent()->AddSet<UHeroAttributeSet>();

	const UConfigRegistryDataAsset* RegistryDataAsset = GameInstanceUtility::GetConfigRegistryDataAsset(GetWorld(), false);

	if (!RegistryDataAsset)
	{
		KzLog::LogError(FString::Printf(TEXT("Cannot initialize %s. Check ConfigRegistryDataAsset on ProjectGameInstance."), *GetName()));

		return;
	}

	const UHeroConfigDataAsset* ConfigDataAsset = RegistryDataAsset->GetHeroConfigDataAsset();

	if (!ConfigDataAsset)
	{
		KzLog::LogError(FString::Printf(TEXT("Cannot initialize %s. HeroConfigDataAsset is not assigned on %s."), *GetName(), *RegistryDataAsset->GetName()));

		return;
	}

	ApplyConfig(*ConfigDataAsset);
}

void AHeroCharacter::ApplyConfig(const UHeroConfigDataAsset& ConfigDataAsset)
{
	CurrentConfigDataAsset = &ConfigDataAsset;

	AbilityHandleMap.Reset();

	ApplyCombatConfig(ConfigDataAsset);

	for (const auto& [InputTag, AbilityClass] : ConfigDataAsset.GetInputAbilityMap())
	{
		if (!InputTag.IsValid())
		{
			continue;
		}

		const FGameplayAbilitySpecHandle Handle = RegisterConfigAbility(AbilityClass);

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

void AHeroCharacter::HandleAbilityInput(const FGameplayTag InputTag)
{
	const FGameplayAbilitySpecHandle* AbilitySpecHandle = AbilityHandleMap.Find(InputTag);

	if (!AbilitySpecHandle)
	{
		return;
	}

	GetAbilitySystemComponent()->TryActivateAbility(*AbilitySpecHandle);
}

bool AHeroCharacter::CanMove() const
{
	const UCharacterMovementComponent* Movement = GetCharacterMovement();

	return Movement && Movement->MovementMode != MOVE_None && !IsMoveInputIgnored() && !GetAbilitySystemComponent()->HasMatchingGameplayTag(CombatGameplayTags::Block_Move);
}
