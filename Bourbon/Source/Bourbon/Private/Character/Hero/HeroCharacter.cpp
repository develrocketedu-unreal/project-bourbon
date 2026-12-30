#include "Character/Hero/HeroCharacter.h"

#include "AbilitySystemComponent.h"
#include "Combat/Attributes/HeroAttributeSet.h"
#include "Combat/Tags/CombatGameplayTags.h"
#include "Data/DataAssets/Config/HeroConfigDataAsset.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
#include "Utilities/GameInstanceUtility.h"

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

	const FCombatConfigInfo* FormConfig = HeroConfig->GetConfigInfo(CurrentHeroFormType);

	if (!FormConfig)
	{
		return;
	}

	InitializeCombatAttributes(*HeroConfig);

	StaminaRecoveryInterval = HeroConfig->GetStaminaRecoveryInterval();
	HeroAttributeSet->InitializeFromConfig(*HeroConfig);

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

float AHeroCharacter::GetStamina() const
{
	return HeroAttributeSet->GetStamina();
}

float AHeroCharacter::GetMaxStamina() const
{
	return HeroAttributeSet->GetMaxStamina();
}

void AHeroCharacter::ConsumeStamina(const float Amount)
{
	if (Amount <= 0.0f)
	{
		return;
	}

	GetAbilitySystemComponent()->SetNumericAttributeBase(UHeroAttributeSet::GetStaminaAttribute(), GetStamina() - Amount);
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
