#include "Data/DataAssets/Config/HeroConfigDataAsset.h"

#include "Animation/AnimInstance.h"
#include "Utilities/KzLog.h"

const FCombatConfigInfo* UHeroConfigDataAsset::GetConfigInfo(const EHeroFormType FormType) const
{
	const FCombatConfigInfo* ConfigInfo;

	switch (FormType)
	{
	case EHeroFormType::Chicken:
		ConfigInfo = &Chicken;
		break;
	case EHeroFormType::Tyranno:
		ConfigInfo = &Tyranno;
		break;
	default:
		KzLog::NotSupportedLog(FormType);
		return nullptr;
	}

	if (!ConfigInfo->GetSkeletalMesh() || !ConfigInfo->GetAnimInstanceClass())
	{
		KzLog::LogError(TEXT("Missing mesh or animation class for %s on %s."), *UEnum::GetValueAsString(FormType), *GetName());

		return nullptr;
	}

	return ConfigInfo;
}
