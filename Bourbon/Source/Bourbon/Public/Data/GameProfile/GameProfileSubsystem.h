#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Data/Tweak/UserTweak.h"
#include "GameProfileSubsystem.generated.h"

class UGameProfile;

UCLASS()
class BOURBON_API UGameProfileSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	bool TryCreateGameProfile();
	bool TryLoadGameProfile();
	bool HasStoredProfile() const;

	FGuid GetPlayerId() const;

#if !UE_BUILD_SHIPPING
	void ApplyTweak(const FUserTweak* UserTweak) const;
#endif

private:
	static bool TrySave(UGameProfile* Profile);

	UPROPERTY(Transient)
	TObjectPtr<UGameProfile> CurrentProfile;
};
