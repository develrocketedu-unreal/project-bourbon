#include "Developments/CombatTest/BattleWidgetTestActor.h"

#include "Character/Hero/HeroCharacter.h"
#include "GameFramework/PlayerController.h"
#include "UserInterface/GameWidgetSubsystem.h"
#include "UserInterface/ViewModels/Battle/BattleViewModel.h"
#include "UserInterface/Widgets/Battle/BattleWidget.h"
#include "Utilities/GameInstanceUtility.h"
#include "Utilities/KzLog.h"

void ABattleWidgetTestActor::BeginPlay()
{
	Super::BeginPlay();

	const APlayerController* PlayerController = GameInstanceUtility::GetFirstLocalPlayerController<APlayerController>(GetWorld());
	AHeroCharacter* HeroCharacter = IsValid(PlayerController) ? PlayerController->GetPawn<AHeroCharacter>() : nullptr;
	if (!HeroCharacter)
	{
		KzLog::LogError(TEXT("Cannot open BattleWidget. The local player has no HeroCharacter."));
		return;
	}

	UAbilitySystemComponent* AbilitySystem = HeroCharacter->GetAbilitySystemComponent();
	if (!AbilitySystem)
	{
		KzLog::LogError(FString::Printf(TEXT("Cannot open BattleWidget. AbilitySystemComponent is missing on %s."), *HeroCharacter->GetName()));
		return;
	}

	UGameWidgetSubsystem* WidgetSubsystem = GameInstanceUtility::GetSubsystem<UGameWidgetSubsystem>(GetWorld());
	if (!WidgetSubsystem)
	{
		return;
	}

	BattleViewModel = NewObject<UBattleViewModel>(this);
	if (!BattleViewModel->TryInitialize(*AbilitySystem))
	{
		BattleViewModel = nullptr;
		return;
	}

	if (!WidgetSubsystem->TryRegisterAndOpen(BattleViewModel.Get(), BattleWidget))
	{
		CloseBattleWidget();
	}
}

void ABattleWidgetTestActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CloseBattleWidget();
	Super::EndPlay(EndPlayReason);
}

void ABattleWidgetTestActor::CloseBattleWidget()
{
	if (BattleViewModel)
	{
		const APlayerController* PlayerController = GameInstanceUtility::GetFirstLocalPlayerController<APlayerController>(GetWorld());
		AHeroCharacter* HeroCharacter = IsValid(PlayerController) ? PlayerController->GetPawn<AHeroCharacter>() : nullptr;
		if (HeroCharacter)
		{
			BattleViewModel->Deinitialize(*HeroCharacter->GetAbilitySystemComponent());
		}

		BattleViewModel = nullptr;
	}

	if (BattleWidget)
	{
		if (UGameWidgetSubsystem* WidgetSubsystem = GameInstanceUtility::GetSubsystem<UGameWidgetSubsystem>(GetWorld(), false))
		{
			WidgetSubsystem->Destroy(BattleWidget);
		}

		BattleWidget = nullptr;
	}
}
