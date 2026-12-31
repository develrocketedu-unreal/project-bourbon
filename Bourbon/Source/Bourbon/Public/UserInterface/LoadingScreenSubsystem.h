#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Utilities/SubsystemGetter.h"
#include "LoadingScreenSubsystem.generated.h"

class SWidget;
class UGameViewportClient;
class UUserWidget;
struct FWorldContext;

UCLASS()
class BOURBON_API ULoadingScreenSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	SUBSYSTEM_GETTER()

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	bool ShowLoading();
	void HideLoading();

private:
	void HandlePreLoadMap(const FWorldContext& WorldContext, const FString& /*MapName*/);

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> LoadingWidget;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> MovieWidget;

	TSharedPtr<SWidget> Overlay;
	TWeakObjectPtr<UGameViewportClient> ActiveViewport;
	TWeakObjectPtr<UWorld> OverlayWorld;

	bool bWasIgnoringInput = false;
};
