#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "CombatAttributeSet.generated.h"

UCLASS()
class BOURBON_API UCombatAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UCombatAttributeSet, Health)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(Health)

	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UCombatAttributeSet, MaxHealth)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(MaxHealth)

	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UCombatAttributeSet, AttackPower)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(AttackPower)

	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UCombatAttributeSet, Defense)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(Defense)

private:
	UPROPERTY()
	FGameplayAttributeData Health;
	UPROPERTY()
	FGameplayAttributeData MaxHealth;

	UPROPERTY()
	FGameplayAttributeData AttackPower;
	UPROPERTY()
	FGameplayAttributeData Defense;
};
