#include "UserInterface/Widgets/Battle/BattleWidget.h"

#include "UserInterface/ViewModels/Battle/BattleViewModel.h"
#include "UserInterface/Widgets/Elements/GaugeWidget.h"
#include "Utilities/KzLog.h"

bool UBattleWidget::TrySetViewModel(UViewModelBase* InViewModel)
{
	UBattleViewModel* ViewModel = Cast<UBattleViewModel>(InViewModel);
	if (!ViewModel || !StaminaBar)
	{
		KzLog::LogError(TEXT("BattleWidget requires a BattleViewModel and a StaminaBar gauge."));
		return false;
	}

	if (GetViewModel<UBattleViewModel>())
	{
		ClearViewModel();
	}

	if (!Super::TrySetViewModel(InViewModel))
	{
		return false;
	}

	ViewModel->OnInsufficientStamina.AddUObject(this, &ThisClass::OnInsufficientStamina);
	return true;
}

void UBattleWidget::ClearViewModel()
{
	if (UBattleViewModel* ViewModel = GetViewModel<UBattleViewModel>())
	{
		ViewModel->OnInsufficientStamina.RemoveAll(this);
	}

	Super::ClearViewModel();
}

void UBattleWidget::OnInsufficientStamina(const FLinearColor& Color, const float Duration)
{
	StaminaBar->PlayFlash(Color, Duration);
	StaminaBar->PlayShake();
}
