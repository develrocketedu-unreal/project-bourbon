#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "GameProfile.generated.h"

UCLASS(NotBlueprintable, NotBlueprintType)
class BOURBON_API UGameProfile final : public USaveGame
{
	GENERATED_BODY()

public:
	UGameProfile();

	FGuid GetPlayerId() const { return PlayerId; }

#if WITH_EDITOR
	void SetPlayerId(const FGuid& InPlayerId) { PlayerId = InPlayerId; }
#endif

private:
	UPROPERTY(SaveGame)
	FGuid PlayerId;

	/*--임시--*/
	UPROPERTY(SaveGame)
	int32 Gold;
	/*--임시--*/
};
