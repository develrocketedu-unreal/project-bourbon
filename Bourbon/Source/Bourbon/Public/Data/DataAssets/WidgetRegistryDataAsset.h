#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "UserInterface/Widgets/BaseWidget.h"
#include "WidgetRegistryDataAsset.generated.h"

USTRUCT(BlueprintType)
struct FWidgetRegistryEntry
{
	GENERATED_BODY()

public:
	const TSubclassOf<UBaseWidget>& GetWidgetType() const { return WidgetType; }
	const TSoftClassPtr<UBaseWidget>& GetWidgetClass() const { return WidgetClass; }

#if WITH_EDITOR
	void SetWidgetType(UClass* InWidgetType) { WidgetType = InWidgetType; }
	void SetWidgetClass(const TSoftClassPtr<UBaseWidget>& InWidgetClass) { WidgetClass = InWidgetClass; }
#endif

private:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Widget", meta=(AllowPrivateAccess="true"))
	TSubclassOf<UBaseWidget> WidgetType;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Widget", meta=(AllowPrivateAccess="true"))
	TSoftClassPtr<UBaseWidget> WidgetClass;
};

UCLASS(BlueprintType)
class BOURBON_API UWidgetRegistryDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	const TArray<FWidgetRegistryEntry>& GetWidgetArray() const { return WidgetArray; }

#if WITH_EDITOR
	bool AddWidgetClass(UClass* InWidgetType, const TSoftClassPtr<UBaseWidget>& InWidgetClass)
	{
		if (!IsValid(InWidgetType) || !InWidgetType->IsChildOf(UBaseWidget::StaticClass()))
		{
			return false;
		}

		for (const FWidgetRegistryEntry& Widget : WidgetArray)
		{
			if (Widget.GetWidgetType() == InWidgetType)
			{
				return false;
			}
		}

		Modify();

		FWidgetRegistryEntry& RegistryEntry = WidgetArray.AddDefaulted_GetRef();
		RegistryEntry.SetWidgetType(InWidgetType);
		RegistryEntry.SetWidgetClass(InWidgetClass);

		(void) MarkPackageDirty();

		return true;
	}

	bool UpdateWidgetClass(const int32 Index, const TSoftClassPtr<UBaseWidget>& InWidgetClass)
	{
		if (!WidgetArray.IsValidIndex(Index) || WidgetArray[Index].GetWidgetClass().ToSoftObjectPath() == InWidgetClass.ToSoftObjectPath())
		{
			return false;
		}

		Modify();

		WidgetArray[Index].SetWidgetClass(InWidgetClass);

		(void) MarkPackageDirty();

		return true;
	}
#endif

private:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Widget", meta=(AllowPrivateAccess="true"))
	TArray<FWidgetRegistryEntry> WidgetArray;
};
