#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Templates/SubclassOf.h"
#include "Data/DataAssets/WidgetRegistryDataAsset.h"
#include "ProjectGameInstance.generated.h"

class UUserWidget;
class UWidgetRegistryDataAsset;

UCLASS()
class BOURBON_API UProjectGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	UUserWidget* GetRootWidget() const { return RootWidget; }
	TSubclassOf<UUserWidget> GetLoadingWidgetClass() const { return LoadingWidgetClass; }

	const TArray<FWidgetRegistryEntry>& GetWidgetArray() const;
	/*--------------------------------------*/

private:
	const UWidgetRegistryDataAsset* GetWidgetRegistryDataAsset() const { return WidgetRegistryDataAsset; }

	UPROPERTY(EditDefaultsOnly, Category="Widget")
	TObjectPtr<UUserWidget> RootWidget = {};
	UPROPERTY(EditDefaultsOnly, Category="Widget")
	TSubclassOf<UUserWidget> LoadingWidgetClass = {};

	UPROPERTY(EditDefaultsOnly, Category="DataAsset")
	TObjectPtr<UWidgetRegistryDataAsset> WidgetRegistryDataAsset = {};
	/*--------------------------------------*/
};
