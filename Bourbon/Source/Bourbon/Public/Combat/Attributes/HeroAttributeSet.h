#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "HeroAttributeSet.generated.h"

UCLASS()
class BOURBON_API UHeroAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, Category = "Ultimate")
	FGameplayAttributeData UltimateCharge;

	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UHeroAttributeSet, UltimateCharge)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(UltimateCharge)
};
