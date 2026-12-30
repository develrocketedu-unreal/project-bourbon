#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BattleWidgetTestActor.generated.h"

class UBattleViewModel;
class UBattleWidget;

UCLASS()
class BOURBON_API ABattleWidgetTestActor : public AActor
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void CloseBattleWidget();

	UPROPERTY(Transient)
	TObjectPtr<UBattleViewModel> BattleViewModel;

	UPROPERTY(Transient)
	TObjectPtr<UBattleWidget> BattleWidget;
};
