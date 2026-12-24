#pragma once

#include "CoreMinimal.h"
#include "Data/Tweak/UserTweak.h"
#include "GameFramework/SaveGame.h"
#include "GameProfile.generated.h"

UCLASS(NotBlueprintable, NotBlueprintType)
class UGameProfile final : public USaveGame
{
	GENERATED_BODY()

public:
	UGameProfile();

	FGuid GetPlayerId() const { return PlayerId; }

#if !UE_BUILD_SHIPPING
	void ApplyTweak(const FUserTweak* UserTweak);
#endif

private:
	UPROPERTY(SaveGame)
	FGuid PlayerId;

	/*--임시--*/
	UPROPERTY(SaveGame)
	int32 Gold;
	/*--임시--*/
};