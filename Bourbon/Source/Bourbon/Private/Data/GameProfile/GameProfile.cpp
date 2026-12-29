#include "Data/GameProfile/GameProfile.h"

UGameProfile::UGameProfile()
{
	PlayerId = FGuid::NewGuid();
}
