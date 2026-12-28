#pragma once

#include "EditorSubsystem.h"
#include "ISourceControlOperation.h"
#include "BlueprintCheckoutSubsystem.generated.h"

class IAssetEditorInstance;
class UAssetEditorSubsystem;

UCLASS()
class UBlueprintCheckoutSubsystem final : public UEditorSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	void OnAssetOpened(UObject* Asset, IAssetEditorInstance* Editor);
	void OnAutoCheckoutFailed(const FString& Filename, const FSourceControlOperationRef& Operation);

	TWeakObjectPtr<UAssetEditorSubsystem> AssetEditors;
};
