#include "Framework/ProjectGameInstance.h"

#include "UObject/ConstructorHelpers.h"

const TArray<FWidgetRegistryEntry>& UProjectGameInstance::GetWidgetArray() const
{
	static const TArray<FWidgetRegistryEntry> EmptyWidgetRegistryArray;

	if (!WidgetRegistryDataAsset)
	{
		return EmptyWidgetRegistryArray;
	}

	return WidgetRegistryDataAsset->GetWidgetArray();
}
