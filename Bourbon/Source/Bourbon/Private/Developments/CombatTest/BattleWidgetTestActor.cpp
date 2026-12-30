#include "Developments/CombatTest/BattleWidgetTestActor.h"

#include "Character/Hero/HeroCharacter.h"
#include "UserInterface/GameWidgetSubsystem.h"
#include "UserInterface/ViewModels/Battle/BattleViewModel.h"
#include "UserInterface/Widgets/Battle/BattleWidget.h"
#include "Utilities/GameInstanceUtility.h"
#include "Utilities/KzLog.h"

void ABattleWidgetTestActor::BeginPlay()
{
	Super::BeginPlay();

	AHeroCharacter* HeroCharacter = GameInstanceUtility::GetHeroCharacter(GetWorld());
	if (!HeroCharacter)
	{
		return;
	}

	UAbilitySystemComponent* AbilitySystem = HeroCharacter->GetAbilitySystemComponent();
	if (!AbilitySystem)
	{
		KzLog::LogError(FString::Printf(TEXT("Cannot open BattleWidget. AbilitySystemComponent is missing on %s."), *HeroCharacter->GetName()));
		return;
	}

	UGameWidgetSubsystem* WidgetSubsystem = UGameWidgetSubsystem::Get(GetWorld());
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
		if (AHeroCharacter* HeroCharacter = GameInstanceUtility::GetHeroCharacter(GetWorld(), false))
		{
			BattleViewModel->Deinitialize(*HeroCharacter->GetAbilitySystemComponent());
		}

		BattleViewModel = nullptr;
	}

	if (BattleWidget)
	{
		if (UGameWidgetSubsystem* WidgetSubsystem = UGameWidgetSubsystem::Get(GetWorld(), false))
		{
			WidgetSubsystem->Destroy(BattleWidget);
		}

		BattleWidget = nullptr;
	}
}
