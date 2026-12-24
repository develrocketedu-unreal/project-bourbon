#include "UserInterface/GameWidgetSubsystem.h"

#include "Blueprint/UserWidget.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Framework/Application/SlateUser.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PawnMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Data/DataAssets/WidgetRegistryDataAsset.h"
#include "UserInterface/Widgets/DialogWidget.h"
#include "Utilities/GameInstanceUtility.h"
#include "Utilities/KzLog.h"

namespace
{
	constexpr int32 DisplayOrderStep = 100;
	constexpr int32 DefaultDisplayOrder = static_cast<int32>(EWidgetPriorityType::Middle) * DisplayOrderStep;
}

void UGameWidgetSubsystem::Deinitialize()
{
	ClearAll();

	Super::Deinitialize();
}

bool UGameWidgetSubsystem::TryEnterDialogInput(UDialogWidget* Dialog)
{
	APlayerController* Controller = Dialog ? Dialog->GetOwningPlayer() : nullptr;
	ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;

	if (!LocalPlayer || !Controller->IsLocalController() || !LocalPlayer->ViewportClient || !Controller->GetWorld() || !Controller->GetWorld()->GetGameViewport())
	{
		return false;
	}

	if (!OpenedDialogArray.IsEmpty() && DialogInputController.Get() != Controller)
	{
		if (DialogInputController.IsValid())
		{
			return false;
		}

		OpenedDialogArray.Reset();
		DialogInputController.Reset();
		PreviousFocus.Reset();
	}

	if (OpenedDialogArray.Contains(Dialog))
	{
		return true;
	}

	if (OpenedDialogArray.IsEmpty())
	{
		DialogInputController = Controller;
		WasMouseCursorVisible = Controller->bShowMouseCursor;
		WasIgnoringViewportInput = LocalPlayer->ViewportClient->IgnoreInput();

		if (const TSharedPtr<FSlateUser> SlateUser = LocalPlayer->GetSlateUser())
		{
			PreviousFocus = SlateUser->GetFocusedWidget();
		}

		Controller->SetIgnoreMoveInput(true);
		Controller->SetIgnoreLookInput(true);

		if (const APawn* Pawn = Controller->GetPawn())
		{
			if (UPawnMovementComponent* Movement = Pawn->GetMovementComponent())
			{
				Movement->StopMovementImmediately();
			}
		}
	}

	const UDialogWidget* PreviousTop = OpenedDialogArray.IsEmpty() ? nullptr : OpenedDialogArray.Last().Get();

	int32 InsertIndex = OpenedDialogArray.Num();

	while (InsertIndex > 0 && CalculateDisplayOrder(OpenedDialogArray[InsertIndex - 1].Get()) > CalculateDisplayOrder(Dialog))
	{
		--InsertIndex;
	}

	OpenedDialogArray.Insert(Dialog, InsertIndex);

	if (OpenedDialogArray.Last().Get() != PreviousTop)
	{
		FocusDialog(OpenedDialogArray.Last().Get(), Controller);
	}

	return true;
}

void UGameWidgetSubsystem::ExitDialogInput(UDialogWidget* Dialog)
{
	const int32 Index = OpenedDialogArray.IndexOfByKey(Dialog);

	if (Index == INDEX_NONE)
	{
		return;
	}

	const bool WasTop = Index == OpenedDialogArray.Num() - 1;

	OpenedDialogArray.RemoveAt(Index);

	if (OpenedDialogArray.IsEmpty())
	{
		RestoreDialogInput();
	}
	else if (WasTop)
	{
		if (APlayerController* Controller = DialogInputController.Get())
		{
			FocusDialog(OpenedDialogArray.Last().Get(), Controller);
		}
	}
}

void UGameWidgetSubsystem::FocusDialog(UDialogWidget* Dialog, APlayerController* Controller)
{
	if (!IsValid(Dialog) || !IsValid(Controller))
	{
		return;
	}

	FInputModeGameAndUI InputMode;
	InputMode.SetWidgetToFocus(Dialog->TakeWidget());
	InputMode.SetHideCursorDuringCapture(false);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);

	Controller->SetInputMode(InputMode);
	Controller->bShowMouseCursor = true;

	Dialog->FocusInitialWidget();
}

void UGameWidgetSubsystem::RestoreDialogInput()
{
	APlayerController* Controller = DialogInputController.Get();

	DialogInputController.Reset();

	if (Controller)
	{
		Controller->SetIgnoreMoveInput(false);
		Controller->SetIgnoreLookInput(false);

		if (Controller->GetWorld() && Controller->GetWorld()->GetGameViewport() && Controller->GetLocalPlayer())
		{
			if (WasIgnoringViewportInput)
			{
				FInputModeUIOnly InputMode;
				InputMode.SetWidgetToFocus(PreviousFocus.Pin());
				InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);

				Controller->SetInputMode(InputMode);
			}
			else
			{
				Controller->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
			}
		}

		Controller->bShowMouseCursor = WasMouseCursorVisible;
	}

	PreviousFocus.Reset();

	WasIgnoringViewportInput = false;
	WasMouseCursorVisible = false;
}

TSubclassOf<UBaseWidget> UGameWidgetSubsystem::ResolveWidgetClass(const TSubclassOf<UBaseWidget> InWidgetClass) const
{
	if (!InWidgetClass)
	{
		KzLog::LogError(TEXT("Cannot resolve UI widget: requested widget type is null."));

		return nullptr;
	}

	const UProjectGameInstance* GameInstance = GameInstanceUtility::GetProjectGameInstance(GetWorld());

	if (!GameInstance)
	{
		KzLog::LogError(TEXT("ProjectGameInstance is unavailable."));

		return nullptr;
	}

	const TArray<FWidgetRegistryEntry>& WidgetEntryArray = GameInstance->GetWidgetArray();

	if (WidgetEntryArray.IsEmpty())
	{
		KzLog::LogError(TEXT("Cannot resolve UI widget '%s': WidgetRegistryDataAsset is not configured or could not be loaded."), *GetNameSafe(InWidgetClass.Get()));

		return nullptr;
	}

	for (const FWidgetRegistryEntry& WidgetEntry : WidgetEntryArray)
	{
		if (WidgetEntry.GetWidgetType() != InWidgetClass)
		{
			continue;
		}

		const TSoftClassPtr<UBaseWidget>& WidgetClass = WidgetEntry.GetWidgetClass();

		UClass* NewWidgetClass = WidgetClass.LoadSynchronous();

		if (!NewWidgetClass || !NewWidgetClass->IsChildOf(InWidgetClass))
		{
			KzLog::LogError(TEXT("Invalid UI widget registration: type='%s', class asset='%s', loaded class='%s'. The class must load and derive from the registered type."),*GetNameSafe(InWidgetClass.Get()),*WidgetClass.ToSoftObjectPath().ToString(),*GetNameSafe(NewWidgetClass));

			return nullptr;
		}

		return NewWidgetClass;
	}

	KzLog::LogError(TEXT("Widget '%s' is not registered in WidgetEntryArray. (entries: %d)."), *GetNameSafe(InWidgetClass.Get()), WidgetEntryArray.Num());

	return nullptr;
}

APlayerController* UGameWidgetSubsystem::GetPlayerController() const
{
	const UProjectGameInstance* GameInstance = GameInstanceUtility::GetProjectGameInstance(GetWorld());

	if (!GameInstance)
	{
		return nullptr;
	}

	return GameInstance->GetFirstLocalPlayerController();
}

UUserWidget* UGameWidgetSubsystem::GetOrCreateRootWidget()
{
	if (IsValid(RootWidget))
	{
		return RootWidget;
	}

	const UProjectGameInstance* GameInstance = GameInstanceUtility::GetProjectGameInstance(GetWorld());

	if (!GameInstance)
	{
		return nullptr;
	}

	const UUserWidget* RootWidgetTemplate = GameInstance->GetRootWidget();

	APlayerController* PlayerController = GetPlayerController();

	if (!IsValid(RootWidgetTemplate) || !PlayerController)
	{
		KzLog::LogError(TEXT("Cannot create UI root: root widget template='%s', PlayerController='%s'. Check the GameInstance RootWidget and local player setup."), *GetNameSafe(RootWidgetTemplate), *GetNameSafe(PlayerController));

		return nullptr;
	}

	RootWidget = DuplicateObject<UUserWidget>(RootWidgetTemplate, PlayerController);

	if (IsValid(RootWidget))
	{
		RootWidget->AddToPlayerScreen();
	}
	else
	{
		KzLog::LogError(TEXT("Failed to duplicate UI root widget template '%s'."), *GetNameSafe(RootWidgetTemplate));
	}

	return RootWidget;
}

UBaseWidget* UGameWidgetSubsystem::FindWidget(const TMap<TObjectPtr<UClass>, FWidgetCollection>& WidgetMap, UClass* WidgetClass)
{
	const FWidgetCollection* Collection = WidgetMap.Find(WidgetClass);

	if (!Collection)
	{
		return nullptr;
	}

	for (UBaseWidget* Widget : Collection->GetWidgetArray())
	{
		if (IsValid(Widget))
		{
			return Widget;
		}
	}

	return nullptr;
}

UBaseWidget* UGameWidgetSubsystem::FindRegisteredWidget(UClass* WidgetClass) const
{
	if (UBaseWidget* Widget = FindWidget(OpenedWidgetMap, WidgetClass))
	{
		return Widget;
	}

	return FindWidget(PooledWidgetMap, WidgetClass);
}

void UGameWidgetSubsystem::ClearWidgetMap(TMap<TObjectPtr<UClass>, FWidgetCollection>& WidgetMap)
{
	for (const auto& Pair : WidgetMap)
	{
		for (UBaseWidget* Widget : Pair.Value.GetWidgetArray())
		{
			if (IsValid(Widget))
			{
				Widget->RemoveFromParent();
			}
		}
	}

	WidgetMap.Empty();
}

void UGameWidgetSubsystem::AddWidget(TMap<TObjectPtr<UClass>, FWidgetCollection>& WidgetMap, UBaseWidget* Widget)
{
	if (!IsValid(Widget))
	{
		return;
	}

	WidgetMap.FindOrAdd(Widget->GetClass()).Add(Widget);
}

void UGameWidgetSubsystem::RemoveWidget(TMap<TObjectPtr<UClass>, FWidgetCollection>& WidgetMap, UBaseWidget* Widget)
{
	if (!IsValid(Widget))
	{
		return;
	}

	UClass* WidgetClass = Widget->GetClass();
	if (FWidgetCollection* Collection = WidgetMap.Find(WidgetClass))
	{
		Collection->Remove(Widget);
		if (Collection->IsEmpty())
		{
			WidgetMap.Remove(WidgetClass);
		}
	}
}

int32 UGameWidgetSubsystem::CalculateDisplayOrder(const UBaseWidget* Widget)
{
	return Widget ? static_cast<int32>(Widget->GetPriorityType()) * DisplayOrderStep : DefaultDisplayOrder;
}

UBaseWidget* UGameWidgetSubsystem::RegisterInternal(const TSubclassOf<UBaseWidget> InWidgetClass)
{
	const TSubclassOf<UBaseWidget> WidgetClass = ResolveWidgetClass(InWidgetClass);

	if (!WidgetClass)
	{
		return nullptr;
	}

	if (UBaseWidget* Widget = FindRegisteredWidget(WidgetClass.Get()))
	{
		return Widget;
	}

	return CreateWidgetInstance(InWidgetClass, WidgetClass);
}

UBaseWidget* UGameWidgetSubsystem::CreateWidgetInstance(const TSubclassOf<UBaseWidget> WidgetType, const TSubclassOf<UBaseWidget> ResolvedWidgetClass)
{
	const TSubclassOf<UBaseWidget> WidgetClass = ResolvedWidgetClass ? ResolvedWidgetClass : ResolveWidgetClass(WidgetType);

	if (!WidgetClass)
	{
		return nullptr;
	}

	APlayerController* PlayerController = GetPlayerController();
	UGameInstance* GameInstance = GetGameInstance();

	if (!PlayerController && (!GameInstance || !GameInstance->GetFirstGamePlayer()))
	{
		KzLog::LogError(TEXT("Cannot register UI widget '%s': no local player is available."), *GetNameSafe(WidgetType.Get()));

		return nullptr;
	}

	UBaseWidget* BaseWidget = PlayerController ? CreateWidget<UBaseWidget>(PlayerController, WidgetClass) : CreateWidget<UBaseWidget>(GameInstance, WidgetClass);

	if (!IsValid(BaseWidget))
	{
		KzLog::LogError(TEXT("CreateWidget failed for registered UI class '%s' (requested type '%s')."), *GetNameSafe(WidgetClass.Get()), *GetNameSafe(WidgetType.Get()));

		return nullptr;
	}

	BaseWidget->SetVisibility(ESlateVisibility::Collapsed);

	AddWidget(PooledWidgetMap, BaseWidget);

	return BaseWidget;
}

UBaseWidget* UGameWidgetSubsystem::OpenInternal(const TSubclassOf<UBaseWidget> WidgetType)
{
	UBaseWidget* BaseWidget = GetInternal(WidgetType);

	if (!BaseWidget)
	{
		KzLog::LogError(TEXT("Cannot open UI widget '%s': it is not registered or could not be resolved."), *GetNameSafe(WidgetType.Get()));

		return nullptr;
	}

	return Open(BaseWidget);
}

UBaseWidget* UGameWidgetSubsystem::OpenNewInternal(const TSubclassOf<UBaseWidget> WidgetType, UViewModelBase* ViewModel)
{
	if (!IsValid(ViewModel))
	{
		KzLog::LogError(TEXT("OpenNew failed: ViewModel is invalid for widget '%s'."), *GetNameSafe(WidgetType.Get()));

		return nullptr;
	}

	const TSubclassOf<UBaseWidget> WidgetClass = ResolveWidgetClass(WidgetType);

	if (!WidgetClass)
	{
		return nullptr;
	}

	bool HasOpenedWidget = false;

	if (const FWidgetCollection* OpenedWidgetCollection = OpenedWidgetMap.Find(WidgetClass.Get()))
	{
		for (const UBaseWidget* OpenedWidget : OpenedWidgetCollection->GetWidgetArray())
		{
			if (IsOpened(OpenedWidget))
			{
				HasOpenedWidget = true;

				break;
			}
		}
	}

	UBaseWidget* BaseWidget = HasOpenedWidget ? CreateWidgetInstance(WidgetType, WidgetClass) : FindRegisteredWidget(WidgetClass.Get());

	if (!BaseWidget)
	{
		if (!HasOpenedWidget)
		{
			KzLog::LogError(TEXT("OpenNew failed: widget '%s' has no registered instance to open."), *GetNameSafe(WidgetType.Get()));
		}

		return nullptr;
	}

	if (!BaseWidget->TrySetViewModel(ViewModel) || !Open(BaseWidget))
	{
		KzLog::LogError(TEXT("OpenNew failed: widget '%s' could not be bound or opened."), *GetNameSafe(BaseWidget));

		if (HasOpenedWidget)
		{
			Destroy(BaseWidget);
		}

		return nullptr;
	}

	return BaseWidget;
}

UBaseWidget* UGameWidgetSubsystem::OpenRegisteredWidgetInternal(UBaseWidget* RegisteredWidget)
{
	if (!RegisteredWidget)
	{
		return nullptr;
	}

	UBaseWidget* OpenedWidget = Open(RegisteredWidget);

	if (!OpenedWidget)
	{
		Destroy(RegisteredWidget);

		return nullptr;
	}

	return OpenedWidget;
}

UBaseWidget* UGameWidgetSubsystem::Open(UBaseWidget* Widget)
{
	if (!IsValid(Widget))
	{
		KzLog::LogError(TEXT("Cannot open UI widget: widget instance is invalid."));

		return nullptr;
	}

	const bool WasOpened = IsOpened(Widget);

	if (!Widget->IsInViewport())
	{
		if (!Widget->AddToPlayerScreen(CalculateDisplayOrder(Widget)) || !Widget->IsInViewport())
		{
			KzLog::LogError(TEXT("Cannot open UI widget '%s': AddToPlayerScreen failed (PlayerController='%s')."), *GetNameSafe(Widget->GetClass()), *GetNameSafe(GetPlayerController()));

			return nullptr;
		}
	}

	RemoveWidget(PooledWidgetMap, Widget);
	AddWidget(OpenedWidgetMap, Widget);

	Widget->SetVisibility(ESlateVisibility::Visible);

	if (!WasOpened)
	{
		if (UDialogWidget* Dialog = Cast<UDialogWidget>(Widget); Dialog && !TryEnterDialogInput(Dialog))
		{
			RemoveWidget(OpenedWidgetMap, Widget);
			Widget->SetVisibility(ESlateVisibility::Collapsed);
			AddWidget(PooledWidgetMap, Widget);
			return nullptr;
		}

		Widget->OnOpened();
	}

	return IsOpened(Widget) ? Widget : nullptr;
}

bool UGameWidgetSubsystem::IsOpened(const UBaseWidget* Widget)
{
	return IsValid(Widget) && Widget->IsInViewport() && Widget->GetVisibility() != ESlateVisibility::Collapsed;
}

UBaseWidget* UGameWidgetSubsystem::GetInternal(const TSubclassOf<UBaseWidget> WidgetType) const
{
	const TSubclassOf<UBaseWidget> WidgetClass = ResolveWidgetClass(WidgetType);

	if (!WidgetClass)
	{
		return nullptr;
	}
	
	return FindRegisteredWidget(WidgetClass.Get());
}

void UGameWidgetSubsystem::Close(UBaseWidget* Widget)
{
	if (!IsValid(Widget))
	{
		return;
	}

	const bool WasOpened = IsOpened(Widget);

	RemoveWidget(OpenedWidgetMap, Widget);

	Widget->SetVisibility(ESlateVisibility::Collapsed);

	AddWidget(PooledWidgetMap, Widget);

	if (UDialogWidget* Dialog = Cast<UDialogWidget>(Widget))
	{
		ExitDialogInput(Dialog);
	}

	if (WasOpened)
	{
		Widget->OnClosed();
	}
}

bool UGameWidgetSubsystem::TryCloseInternal(const TSubclassOf<UBaseWidget> WidgetType)
{
	const TSubclassOf<UBaseWidget> WidgetClass = ResolveWidgetClass(WidgetType);

	if (!WidgetClass)
	{
		return false;
	}

	UBaseWidget* Widget = FindWidget(OpenedWidgetMap, WidgetClass.Get());

	if (!Widget)
	{
		return false;
	}

	Close(Widget);

	return true;
}

bool UGameWidgetSubsystem::TryCloseAllInternal(const TSubclassOf<UBaseWidget> WidgetType)
{
	const TSubclassOf<UBaseWidget> WidgetClass = ResolveWidgetClass(WidgetType);

	if (!WidgetClass)
	{
		return false;
	}

	const FWidgetCollection* Collection = OpenedWidgetMap.Find(WidgetClass.Get());

	if (!Collection)
	{
		return false;
	}

	const TArray<TObjectPtr<UBaseWidget>> ToCloseWidgetArray = Collection->GetWidgetArray();
	bool ClosedAny = false;

	for (UBaseWidget* Widget : ToCloseWidgetArray)
	{
		if (IsValid(Widget))
		{
			Close(Widget);

			ClosedAny = true;
		}
	}

	return ClosedAny;
}

bool UGameWidgetSubsystem::TryDestroyInternal(const TSubclassOf<UBaseWidget> WidgetType)
{
	UBaseWidget* Widget = GetInternal(WidgetType);

	if (!Widget)
	{
		return false;
	}

	Destroy(Widget);

	return true;
}

bool UGameWidgetSubsystem::TryDestroyAllInternal(const TSubclassOf<UBaseWidget> WidgetType)
{
	const TSubclassOf<UBaseWidget> WidgetClass = ResolveWidgetClass(WidgetType);

	if (!WidgetClass)
	{
		return false;
	}

	TArray<TObjectPtr<UBaseWidget>> ToDestroyWidgetArray;
	if (const FWidgetCollection* Collection = OpenedWidgetMap.Find(WidgetClass.Get()))
	{
		ToDestroyWidgetArray = Collection->GetWidgetArray();
	}

	if (const FWidgetCollection* Collection = PooledWidgetMap.Find(WidgetClass.Get()))
	{
		for (UBaseWidget* Widget : Collection->GetWidgetArray())
		{
			ToDestroyWidgetArray.AddUnique(Widget);
		}
	}

	bool DestroyedAny = false;

	for (UBaseWidget* Widget : ToDestroyWidgetArray)
	{
		if (IsValid(Widget))
		{
			Destroy(Widget);
			DestroyedAny = true;
		}
	}

	return DestroyedAny;
}

void UGameWidgetSubsystem::Destroy(UBaseWidget* Widget)
{
	if (!IsValid(Widget))
	{
		return;
	}

	Close(Widget);

	RemoveWidget(OpenedWidgetMap, Widget);
	RemoveWidget(PooledWidgetMap, Widget);

	Widget->RemoveFromParent();
	Widget->ClearViewModel();
}

void UGameWidgetSubsystem::ClearAll()
{
	TArray<TObjectPtr<UBaseWidget>> OpenWidgetArray;

	for (const auto& Pair : OpenedWidgetMap)
	{
		OpenWidgetArray.Append(Pair.Value.GetWidgetArray());
	}

	OpenedDialogArray.Reset();
	RestoreDialogInput();

	for (UBaseWidget* Widget : OpenWidgetArray)
	{
		Close(Widget);
	}

	ClearWidgetMap(OpenedWidgetMap);
	ClearWidgetMap(PooledWidgetMap);

	if (IsValid(RootWidget))
	{
		RootWidget->RemoveFromParent();
	}

	RootWidget = nullptr;
}
