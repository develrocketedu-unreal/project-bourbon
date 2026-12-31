#include "Character/Hero/HeroCharacter.h"

#include "AbilitySystemComponent.h"
#include "Combat/Attributes/HeroAttributeSet.h"
#include "Combat/Tags/CombatGameplayTags.h"
#include "Data/DataAssets/Config/GameConfigDataAsset.h"
#include "Data/DataAssets/Config/HeroConfigDataAsset.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
#include "Utilities/GameInstanceUtility.h"
#include "Utilities/KzLog.h"

AHeroCharacter::AHeroCharacter()
{
	HeroAttributeSet = CreateDefaultSubobject<UHeroAttributeSet>(TEXT("HeroAttributeSet"));
}

void AHeroCharacter::BeginPlay()
{
	Super::BeginPlay();

	const UHeroConfigDataAsset* HeroConfig = GameInstanceUtility::GetHeroConfigDataAsset(GetWorld());

	if (!HeroConfig)
	{
		return;
	}

	const UGameConfigDataAsset* GameConfig = GameInstanceUtility::GetGameConfigDataAsset(GetWorld());

	if (!GameConfig)
	{
		return;
	}

	if (GameConfig->GetBaseKnockbackSpeed() <= 0.0f)
	{
		KzLog::LogError(TEXT("Cannot initialize %s. BaseKnockbackSpeed must be positive on %s."), *GetName(), *GameConfig->GetName());

		return;
	}

	const FCombatConfigInfo* FormConfig = HeroConfig->GetConfigInfo(CurrentHeroFormType);

	if (!FormConfig)
	{
		return;
	}

	InitializeCombatAttributes(*HeroConfig);

	StaminaRecoveryInterval = HeroConfig->GetStaminaRecoveryInterval();
	HeroAttributeSet->InitializeFromConfig(*HeroConfig, *GameConfig);

	ApplyHeroConfigInfo(CurrentHeroFormType, *FormConfig);
}

void AHeroCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(StaminaRecoveryTimeEvent);

	Super::EndPlay(EndPlayReason);
}

void AHeroCharacter::ApplyConfig(const EHeroFormType HeroFormType)
{
	const UHeroConfigDataAsset* ConfigDataAsset = GameInstanceUtility::GetHeroConfigDataAsset(GetWorld());

	if (!ConfigDataAsset)
	{
		return;
	}

	if (const FCombatConfigInfo* FormConfig = ConfigDataAsset->GetConfigInfo(HeroFormType))
	{
		ApplyHeroConfigInfo(HeroFormType, *FormConfig);
	}
}

void AHeroCharacter::ApplyHeroConfigInfo(const EHeroFormType HeroFormType, const FCombatConfigInfo& ConfigInfo)
{
	CurrentHeroFormType = HeroFormType;
	AbilityHandleMap.Reset();

	ApplyCombatForm(ConfigInfo);

	for (const auto& [InputTag, AbilityClass] : ConfigInfo.GetInputAbilityMap())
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

void AHeroCharacter::AddExperience(const int32 Amount)
{
	if (Amount <= 0)
	{
		return;
	}

	Experience += Amount;

	KzLog::LogInfo(TEXT("Experience collected - Amount=%d, Total=%d"), Amount, Experience);
}

float AHeroCharacter::GetStamina() const
{
	return HeroAttributeSet->GetStamina();
}

float AHeroCharacter::GetMaxStamina() const
{
	return HeroAttributeSet->GetMaxStamina();
}

float AHeroCharacter::GetStaminaCost(const FGameplayTagContainer& AbilityTags) const
{
	if (AbilityTags.HasTagExact(CombatGameplayTags::Ability_Dodge))
	{
		return HeroAttributeSet->GetDodgeStaminaCost();
	}

	if (AbilityTags.HasTagExact(CombatGameplayTags::Ability_Parry))
	{
		return HeroAttributeSet->GetParryStaminaCost();
	}

	return 0.0f;
}

bool AHeroCharacter::CheckStaminaCost(const FGameplayTagContainer& AbilityTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!HeroAttributeSet)
	{
		KzLog::LogError(TEXT("Cannot check stamina cost. HeroAttributeSet is missing on %s."), *GetName());

		return false;
	}

	if (GetStamina() >= GetStaminaCost(AbilityTags))
	{
		return true;
	}

	if (OptionalRelevantTags)
	{
		OptionalRelevantTags->AddTag(CombatGameplayTags::Ability_Failure_InsufficientStamina);
	}

	return false;
}

void AHeroCharacter::ConsumeStamina(const FGameplayTagContainer& AbilityTags)
{
	if (!HeroAttributeSet)
	{
		KzLog::LogError(TEXT("Cannot consume stamina. HeroAttributeSet is missing on %s."), *GetName());

		return;
	}

	const float Amount = GetStaminaCost(AbilityTags);
	const float CurrentStamina = GetStamina();

	if (Amount <= 0.0f || CurrentStamina < Amount)
	{
		return;
	}

	GetAbilitySystemComponent()->SetNumericAttributeBase(UHeroAttributeSet::GetStaminaAttribute(), CurrentStamina - Amount);
	StartStaminaRecovery(HeroAttributeSet->GetStaminaRecoveryDelay());
}

void AHeroCharacter::StartStaminaRecovery(const float Delay)
{
	GetWorldTimerManager().SetTimer(StaminaRecoveryTimeEvent, this, &ThisClass::RecoverStamina, StaminaRecoveryInterval, true, Delay + StaminaRecoveryInterval);
}

void AHeroCharacter::RecoverStamina()
{
	const float Interval = GetWorldTimerManager().GetTimerRate(StaminaRecoveryTimeEvent);
	const float Amount = HeroAttributeSet->GetStaminaRecoveryPerSecond() * Interval;

	GetAbilitySystemComponent()->SetNumericAttributeBase(UHeroAttributeSet::GetStaminaAttribute(), GetStamina() + Amount);

	if (GetStamina() >= GetMaxStamina())
	{
		GetWorldTimerManager().ClearTimer(StaminaRecoveryTimeEvent);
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

bool AHeroCharacter::CanMove() const
{
	const UCharacterMovementComponent* Movement = GetCharacterMovement();

	return Movement && Movement->MovementMode != MOVE_None && !IsMoveInputIgnored() && !GetAbilitySystemComponent()->HasMatchingGameplayTag(CombatGameplayTags::Block_Move);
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
