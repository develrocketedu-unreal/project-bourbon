#include "TweakLoader.h"
#include "Containers/Map.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	auto& GetRegistrations()
	{
		static TMap<FString, const BBTweak::FRegistration*> RegistrationMap;
		return RegistrationMap;
	}

	// Merge mappings only. Scalars and sequences replace the shared value.
	void MergeYaml(YAML::Node Base, const YAML::Node& Override)
	{
		for (const auto& Item : Override)
		{
			const std::string Key = Item.first.as<std::string>();
			if (Item.second.IsMap() && Base[Key].IsMap())
			{
				MergeYaml(Base[Key], Item.second);
			}
			else
			{
				Base[Key] = Item.second;
			}
		}
	}
}

BBTweak::FRegistration::FRegistration(FString TypeName, const TCHAR* InTypeKey, FLoader InLoad)
	: TypeKey(InTypeKey), Load(InLoad)
{
	TypeName.RemoveFromStart(TEXT("F"), ESearchCase::CaseSensitive);
	TypeName.RemoveFromEnd(TEXT("Tweak"), ESearchCase::CaseSensitive);
	FileName = TypeName + TEXT(".yaml");
	GetRegistrations().Add(FileName, this);
}

BBTweak::FRegistration::~FRegistration()
{
	if (Find(FileName) == this)
	{
		GetRegistrations().Remove(FileName);
	}
}

const BBTweak::FRegistration* BBTweak::FRegistration::Find(const FString& FileName)
{
	return GetRegistrations().FindRef(FileName);
}

void BBTweak::Private::ReadLayers(const FString& SharedPath, const FString& CustomPath,
	TFunctionRef<bool(const std::string&, FString&)> Deserialize, FString& Error)
{
	Error.Reset();
	FString Path = SharedPath;
	try
	{
		FString Contents;
		if (!FFileHelper::LoadFileToString(Contents, *Path))
		{
			Error = FString::Printf(TEXT("Cannot read %s"), *Path);
			return;
		}

		const std::string SharedText = TCHAR_TO_UTF8(*Contents);
		if (!Deserialize(SharedText, Error))
		{
			Error = Path + TEXT(": ") + Error;
			return;
		}
		if (!FPaths::FileExists(CustomPath))
		{
			return;
		}

		Path = CustomPath;
		if (!FFileHelper::LoadFileToString(Contents, *Path))
		{
			Error = FString::Printf(TEXT("Cannot read %s"), *Path);
			return;
		}
		const YAML::Node Override = YAML::Load(TCHAR_TO_UTF8(*Contents));
		if (!Override.IsMap())
		{
			Error = Path + TEXT(": expected a YAML mapping");
			return;
		}

		YAML::Node Merged = YAML::Load(SharedText);
		MergeYaml(Merged, Override);
		if (!Deserialize(YAML::Dump(Merged), Error))
		{
			Error = Path + TEXT(": ") + Error;
		}
	}
	catch (const std::exception& Exception)
	{
		Error = Path + TEXT(": ") + UTF8_TO_TCHAR(Exception.what());
	}
}
