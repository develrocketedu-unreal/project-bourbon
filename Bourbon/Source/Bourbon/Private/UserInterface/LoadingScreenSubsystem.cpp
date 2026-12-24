#include "UserInterface/LoadingScreenSubsystem.h"

#include "Blueprint/UserWidget.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/ProjectGameInstance.h"
#include "MoviePlayer.h"
#include "Utilities/KzLog.h"

void ULoadingScreenSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	FCoreUObjectDelegates::PreLoadMapWithContext.AddUObject(this, &ThisClass::HandlePreLoadMap);
}

void ULoadingScreenSubsystem::Deinitialize()
{
	FCoreUObjectDelegates::PreLoadMapWithContext.RemoveAll(this);

	HideLoading();

	MovieWidget = nullptr;

	Super::Deinitialize();
}

void ULoadingScreenSubsystem::HandlePreLoadMap(const FWorldContext& WorldContext, const FString& /*MapName*/)
{
	if (WorldContext.OwningGameInstance != GetGameInstance() || !WorldContext.GameViewport || !ShowLoading() || !IsMoviePlayerEnabled() || GetMoviePlayer()->IsMovieCurrentlyPlaying())
	{
		return;
	}

	// MoviePlayer draws on its own thread. Use a separate native Slate tree without the UserWidget event wrapper.
	if (!MovieWidget)
	{
		MovieWidget = CreateWidget<UUserWidget>(GetGameInstance(), LoadingWidget->GetClass());
	}

	if (!MovieWidget || !MovieWidget->GetRootWidget())
	{
		KzLog::LogError(TEXT("Cannot create the MoviePlayer loading widget."));

		return;
	}

	FLoadingScreenAttributes Attributes;
	Attributes.WidgetLoadingScreen = MovieWidget->GetRootWidget()->TakeWidget();

	GetMoviePlayer()->SetupLoadingScreen(Attributes);
}

bool ULoadingScreenSubsystem::ShowLoading()
{
	UProjectGameInstance* GameInstance = Cast<UProjectGameInstance>(GetGameInstance());
	UGameViewportClient* Viewport = GameInstance ? GameInstance->GetGameViewportClient() : nullptr;

	if (!Viewport || !FSlateApplication::IsInitialized())
	{
		KzLog::LogError(TEXT("Cannot show the loading screen without a game viewport and Slate."));

		return false;
	}

	if (Overlay && ActiveViewport.Get() == Viewport)
	{
		return true;
	}

	HideLoading();

	const TSubclassOf<UUserWidget> WidgetClass = GameInstance->GetLoadingWidgetClass();

	if (!WidgetClass)
	{
		KzLog::LogError(TEXT("LoadingWidgetClass is not configured on ProjectGameInstance."));

		return false;
	}

	LoadingWidget = CreateWidget<UUserWidget>(GameInstance, WidgetClass);

	if (!LoadingWidget || !LoadingWidget->GetRootWidget())
	{
		KzLog::LogError(TEXT("Cannot create the loading widget."));

		LoadingWidget = nullptr;

		return false;
	}

	ActiveViewport = Viewport;
	OverlayWorld = Viewport->GetWorld();
	bWasIgnoringInput = Viewport->IgnoreInput();
	Viewport->SetIgnoreInput(true);
	Overlay = LoadingWidget->TakeWidget();
	Viewport->AddViewportWidgetContent(Overlay.ToSharedRef(), 10000);

	return true;
}

void ULoadingScreenSubsystem::HideLoading()
{
	if (UGameViewportClient* Viewport = ActiveViewport.Get())
	{
		Viewport->RemoveViewportWidgetContent(Overlay.ToSharedRef());
		Viewport->SetIgnoreInput(OverlayWorld.IsValid() && OverlayWorld.Get() == Viewport->GetWorld() && bWasIgnoringInput);
	}

	OverlayWorld.Reset();
	ActiveViewport.Reset();
	Overlay.Reset();

	LoadingWidget = nullptr;
}
