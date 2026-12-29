#pragma once

#include "CoreMinimal.h"
#include "Character/CombatCharacter.h"
#include "GameplayTagContainer.h"
#include "HeroCharacter.generated.h"

UCLASS(Abstract)
class BOURBON_API AHeroCharacter : public ACombatCharacter
{
	GENERATED_BODY()

public:
	void HandleMoveInput(const FVector& MoveDirection);
	const FVector& GetMoveInputDirection() const { return MoveInputDirection; }
	void HandleAbilityInput(FGameplayTag InputTag);

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(EditDefaultsOnly, Category = "Hero|Abilities", meta = (Categories = "Input"))
	TMap<FGameplayTag, TSubclassOf<UGameplayAbility>> InputAbilityMap;

	TMap<FGameplayTag, FGameplayAbilitySpecHandle> AbilityHandleMap;

	FVector MoveInputDirection = FVector::ZeroVector;

	bool CanMove() const;
};
