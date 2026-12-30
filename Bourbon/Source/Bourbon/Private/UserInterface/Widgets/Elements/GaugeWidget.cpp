#include "UserInterface/Widgets/Elements/GaugeWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Utilities/KzLog.h"

void UGaugeWidget::SetPercent(const float Percent)
{
	if (!GaugeBar)
	{
		KzLog::LogError(TEXT("Cannot set gauge percent. GaugeBar is missing."));
		return;
	}

	GaugeBar->SetPercent(Percent);
}

void UGaugeWidget::SetColor(const FLinearColor Color)
{
	if (!GaugeBar)
	{
		KzLog::LogError(TEXT("Cannot set gauge color. GaugeBar is missing."));
		return;
	}

	GaugeBar->SetFillColorAndOpacity(Color);
}

void UGaugeWidget::PlayFlash(const FLinearColor Color, const float Duration)
{
	if (!FlashBackground || !Flash || Duration <= 0.0f)
	{
		KzLog::LogError(TEXT("Gauge flash requires FlashBackground, Flash and a positive duration."));
		return;
	}

	FlashBackground->SetColorAndOpacity(Color);
	const float PlaybackSpeed = (Flash->GetEndTime() - Flash->GetStartTime()) / Duration;
	PlayAnimation(Flash, 0.0f, 1, EUMGSequencePlayMode::Forward, PlaybackSpeed, true);
}

void UGaugeWidget::PlayShake()
{
	if (!Shake)
	{
		KzLog::LogError(TEXT("Cannot shake the gauge. Shake animation is missing."));
		return;
	}

	PlayAnimation(Shake, 0.0f, 1, EUMGSequencePlayMode::Forward, 1.0f, true);
}
