#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Enums/WidgetEnums.h"
#include "UserInterface/ViewModels/Base/ViewModelBase.h"
#include "BaseWidget.generated.h"

class UBasePanel;

UCLASS(Abstract, Blueprintable)
class BOURBON_API UBaseWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual EWidgetPriorityType GetPriorityType() const { return PriorityType; }
	virtual bool TrySetViewModel(UViewModelBase* InViewModel);

	virtual void ClearViewModel();

	virtual void OnOpened();
	void SetOpenedHandler(FSimpleDelegate Handler);
	virtual void OnClosed();
	void SetClosedHandler(FSimpleDelegate Handler);

protected:
	void SelfClose();

	template <typename TViewModel>
	TViewModel* GetViewModel() const
	{
		static_assert(TIsDerivedFrom<TViewModel, UViewModelBase>::Value, "TViewModel must derive from UViewModelBase");

		return Cast<TViewModel>(AssignedViewModel);
	}

private:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="UI", meta=(AllowPrivateAccess=true))
	EWidgetPriorityType PriorityType = EWidgetPriorityType::Middle;

	UPROPERTY(Transient)
	TObjectPtr<UViewModelBase> AssignedViewModel;

	FSimpleDelegate OpenedEvent;
	FSimpleDelegate ClosedEvent;
};
