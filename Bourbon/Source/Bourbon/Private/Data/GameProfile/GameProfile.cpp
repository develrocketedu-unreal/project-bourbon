#include "Data/GameProfile/GameProfile.h"

UGameProfile::UGameProfile()
{
	PlayerId = FGuid::NewGuid();
}

#if !UE_BUILD_SHIPPING
void UGameProfile::ApplyTweak(const FUserTweak* UserTweak)
{
	Gold = UserTweak->Gold;
}
#endif