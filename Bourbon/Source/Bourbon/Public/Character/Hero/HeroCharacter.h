#pragma once

#include "CoreMinimal.h"
#include "Character/CombatCharacter.h"
#include "Data/DataAssets/Config/HeroConfigDataAsset.h"
#include "GameplayTagContainer.h"
#include "HeroCharacter.generated.h"

UCLASS(Abstract)
class BOURBON_API AHeroCharacter : public ACombatCharacter
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;

	void ApplyConfig(const UHeroConfigDataAsset& ConfigDataAsset);

	const UHeroConfigDataAsset* GetCurrentConfigDataAsset() const { return CurrentConfigDataAsset; }

	void HandleMoveInput(const FVector& MoveDirection);
	void HandleAbilityInput(const FGameplayTag InputTag);

	const FVector& GetMoveInputDirection() const { return MoveInputDirection; }

private:
	UPROPERTY(Transient)
	TObjectPtr<const UHeroConfigDataAsset> CurrentConfigDataAsset;

	TMap<FGameplayTag, FGameplayAbilitySpecHandle> AbilityHandleMap;

	FVector MoveInputDirection = FVector::ZeroVector;

	bool CanMove() const;
};
