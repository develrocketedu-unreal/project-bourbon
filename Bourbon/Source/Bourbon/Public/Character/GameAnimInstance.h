#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "GameAnimInstance.generated.h"

UCLASS(Transient, Blueprintable)
class BOURBON_API UGameAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeUpdateAnimation(const float DeltaSeconds) override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Combat")
	void OnDodgeStarted();

	UFUNCTION(BlueprintImplementableEvent, Category = "Combat")
	void OnParryStarted();

private:
	UPROPERTY(BlueprintReadOnly, Category = "Movement", meta = (AllowPrivateAccess = "true"))
	bool bIsMoving = false;
};
