#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UserInterface/ViewModels/Base/ViewModelBase.h"
#include "UserInterface/Widgets/BaseWidget.h"
#include "Utilities/KzLog.h"
#include "Utilities/SubsystemGetter.h"
#include "GameWidgetSubsystem.generated.h"

class APlayerController;
class SWidget;
class UDialogWidget;

USTRUCT()
struct BOURBON_API FWidgetCollection
{
	GENERATED_BODY()

public:
	const TArray<TObjectPtr<UBaseWidget>>& GetWidgetArray() const { return WidgetArray; }

	void Add(UBaseWidget* Widget) { WidgetArray.AddUnique(Widget); }
	void Remove(UBaseWidget* Widget) { WidgetArray.Remove(Widget); }

	bool IsEmpty() const { return WidgetArray.IsEmpty(); }

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBaseWidget>> WidgetArray;
};

UCLASS(Config=Game)
class BOURBON_API UGameWidgetSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	SUBSYSTEM_GETTER()

	virtual void Deinitialize() override;

	template <typename TWidget>
	TWidget* Open()
	{
		static_assert(TIsDerivedFrom<TWidget, UBaseWidget>::Value, "TWidget must derive from UBaseWidget");

		return Cast<TWidget>(OpenInternal(TWidget::StaticClass()));
	}

	template <typename TWidget>
	TWidget* Get()
	{
		static_assert(TIsDerivedFrom<TWidget, UBaseWidget>::Value, "TWidget must derive from UBaseWidget");

		return Cast<TWidget>(GetInternal(TWidget::StaticClass()));
	}

	template <typename TWidget>
	TWidget* Register()
	{
		static_assert(TIsDerivedFrom<TWidget, UBaseWidget>::Value, "TWidget must derive from UBaseWidget");

		return Cast<TWidget>(RegisterInternal(TWidget::StaticClass()));
	}

	template <typename TWidget>
	bool TryClose()
	{
		static_assert(TIsDerivedFrom<TWidget, UBaseWidget>::Value, "TWidget must derive from UBaseWidget");

		return TryCloseInternal(TWidget::StaticClass());
	}

	template <typename TWidget>
	bool TryCloseAll()
	{
		static_assert(TIsDerivedFrom<TWidget, UBaseWidget>::Value, "TWidget must derive from UBaseWidget");

		return TryCloseAllInternal(TWidget::StaticClass());
	}

	template <typename TWidget>
	bool TryDestroy()
	{
		static_assert(TIsDerivedFrom<TWidget, UBaseWidget>::Value, "TWidget must derive from UBaseWidget");

		return TryDestroyInternal(TWidget::StaticClass());
	}

	template <typename TWidget>
	bool TryDestroyAll()
	{
		static_assert(TIsDerivedFrom<TWidget, UBaseWidget>::Value, "TWidget must derive from UBaseWidget");

		return TryDestroyAllInternal(TWidget::StaticClass());
	}

	template <typename TWidget, typename TViewModel>
	TWidget* OpenNew(TViewModel* ViewModel)
	{
		static_assert(TIsDerivedFrom<TWidget, UBaseWidget>::Value, "TWidget must derive from UBaseWidget");
		static_assert(TIsDerivedFrom<TViewModel, UViewModelBase>::Value, "TViewModel must derive from UViewModelBase");

		return Cast<TWidget>(OpenNewInternal(TWidget::StaticClass(), ViewModel));
	}

	template <typename TWidget, typename TViewModel>
	TWidget* Register(TViewModel* ViewModel)
	{
		static_assert(TIsDerivedFrom<TWidget, UBaseWidget>::Value, "TWidget must derive from UBaseWidget");
		static_assert(TIsDerivedFrom<TViewModel, UViewModelBase>::Value, "TViewModel must derive from UViewModelBase");

		TWidget* Widget = Register<TWidget>();

		if (!Widget)
		{
			KzLog::LogError(TEXT("Register failed: no widget instance for '%s'."), *TWidget::StaticClass()->GetName());

			return nullptr;
		}

		if (!IsValid(ViewModel))
		{
			KzLog::LogError(TEXT("Register failed: ViewModel is invalid for widget '%s'."), *TWidget::StaticClass()->GetName());

			Destroy(Widget);

			return nullptr;
		}

		if (!Widget->TrySetViewModel(ViewModel))
		{
			KzLog::LogError(TEXT("Register failed: widget '%s' rejected ViewModel '%s'."), *TWidget::StaticClass()->GetName(), *GetNameSafe(ViewModel));

			Destroy(Widget);

			return nullptr;
		}

		return Widget;
	}

	template <typename TWidget, typename TViewModel>
	bool TryRegisterAndOpen(TViewModel* ViewModel, TObjectPtr<TWidget>& OutWidget)
	{
		static_assert(TIsDerivedFrom<TWidget, UBaseWidget>::Value, "TWidget must derive from UBaseWidget");
		static_assert(TIsDerivedFrom<TViewModel, UViewModelBase>::Value, "TViewModel must derive from UViewModelBase");

		OutWidget = Cast<TWidget>(OpenRegisteredWidgetInternal(Register<TWidget>(ViewModel)));

		return OutWidget != nullptr;
	}

	template <typename TWidget>
	bool TryRegisterAndOpen(TObjectPtr<TWidget>& OutWidget)
	{
		static_assert(TIsDerivedFrom<TWidget, UBaseWidget>::Value, "TWidget must derive from UBaseWidget");

		OutWidget = Cast<TWidget>(OpenRegisteredWidgetInternal(Register<TWidget>()));

		return OutWidget != nullptr;
	}

	UBaseWidget* Open(UBaseWidget* Widget);
	static bool IsOpened(const UBaseWidget* Widget);

	void Close(UBaseWidget* Widget);
	void Destroy(UBaseWidget* Widget);
	void ClearAll();

private:
	bool TryEnterDialogInput(UDialogWidget* Dialog);
	void ExitDialogInput(UDialogWidget* Dialog);

	UBaseWidget* RegisterInternal(TSubclassOf<UBaseWidget> InWidgetClass);
	UBaseWidget* OpenInternal(TSubclassOf<UBaseWidget> WidgetType);
	UBaseWidget* OpenNewInternal(TSubclassOf<UBaseWidget> WidgetType, UViewModelBase* ViewModel);
	UBaseWidget* OpenRegisteredWidgetInternal(UBaseWidget* RegisteredWidget);

	bool TryCloseInternal(TSubclassOf<UBaseWidget> WidgetType);
	bool TryCloseAllInternal(TSubclassOf<UBaseWidget> WidgetType);
	bool TryDestroyInternal(TSubclassOf<UBaseWidget> WidgetType);
	bool TryDestroyAllInternal(TSubclassOf<UBaseWidget> WidgetType);

	UBaseWidget* GetInternal(TSubclassOf<UBaseWidget> WidgetType) const;

	UBaseWidget* CreateWidgetInstance(TSubclassOf<UBaseWidget> WidgetType, TSubclassOf<UBaseWidget> ResolvedWidgetClass = nullptr);

	TSubclassOf<UBaseWidget> ResolveWidgetClass(const TSubclassOf<UBaseWidget> InWidgetClass) const;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> RootWidget;

	UPROPERTY(Transient)
	TMap<TObjectPtr<UClass>, FWidgetCollection> OpenedWidgetMap;
	UPROPERTY(Transient)
	TMap<TObjectPtr<UClass>, FWidgetCollection> PooledWidgetMap;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UDialogWidget>> OpenedDialogArray;

	TWeakObjectPtr<APlayerController> DialogInputController;
	TWeakPtr<SWidget> PreviousFocus;

	bool WasIgnoringViewportInput = false;
	bool WasMouseCursorVisible = false;
	bool IsClearingWidgets = false;

	static void FocusDialog(UDialogWidget* Dialog, APlayerController* Controller);
	void RestoreDialogInput();

	APlayerController* GetPlayerController() const;

	UUserWidget* GetOrCreateRootWidget();

	static UBaseWidget* FindWidget(const TMap<TObjectPtr<UClass>, FWidgetCollection>& WidgetMap, UClass* WidgetClass);
	UBaseWidget* FindRegisteredWidget(UClass* WidgetClass) const;
	static void ClearWidgetMap(TMap<TObjectPtr<UClass>, FWidgetCollection>& WidgetMap);

	static void AddWidget(TMap<TObjectPtr<UClass>, FWidgetCollection>& WidgetMap, UBaseWidget* Widget);
	static void RemoveWidget(TMap<TObjectPtr<UClass>, FWidgetCollection>& WidgetMap, UBaseWidget* Widget);

	static int32 CalculateDisplayOrder(const UBaseWidget* Widget);
};
