#pragma once

#include "Containers/UnrealString.h"
#include "Misc/GeneratedTypeName.h"
#include "Templates/Function.h"
#include "Templates/SharedPointer.h"

THIRD_PARTY_INCLUDES_START

#pragma push_macro("check")
#undef check
#include <rfl/DefaultIfMissing.hpp>
#include <rfl/NoExtraFields.hpp>
#include <rfl/yaml/read.hpp>
#pragma pop_macro("check")

THIRD_PARTY_INCLUDES_END

namespace BBTweak
{
	namespace Private
	{
		BBTWEAK_API void ReadLayers(const FString& SharedPath, const FString& CustomPath, TFunctionRef<bool(const std::string&, FString&)> Deserialize, FString& Error);
	}

	// Keep the shared value if the optional override cannot be read or converted.
	template<typename TYaml>
	TSharedPtr<const TYaml> LoadYaml(const FString& SharedPath, const FString& CustomPath, FString& Error)
	{
		TSharedPtr<const TYaml> Value;

		Private::ReadLayers(SharedPath, CustomPath, [&Value](const std::string& Text, FString& Reason)
		{
			auto Result = rfl::yaml::read<TYaml, rfl::DefaultIfMissing, rfl::NoExtraFields>(Text);

			if (!Result)
			{
				Reason = UTF8_TO_TCHAR(Result.error().what().c_str());
				return false;
			}

			Value = MakeShared<TYaml>(std::move(Result).value());

			return true;
		}, Error);

		return Value;
	}

	struct BBTWEAK_API FRegistration
	{
		using FLoader = TSharedPtr<const void> (*)(const FString&, const FString&, FString&);

		FRegistration(FString TypeName, const TCHAR* InTypeKey, FLoader InLoad);
		~FRegistration();
		FRegistration(const FRegistration&) = delete;
		FRegistration& operator=(const FRegistration&) = delete;

		static const FRegistration* Find(const FString& FileName);

		const TCHAR* const TypeKey;
		const FLoader Load;

	private:
		FString FileName;
	};

	namespace Private
	{
		template<typename T>
		TSharedPtr<const void> LoadRegistered(const FString& Shared, const FString& Custom, FString& Error)
		{
			return LoadYaml<T>(Shared, Custom, Error);
		}
	}
}

// Include this header in a compiled translation unit. FUserTweak maps to User.yaml.
#define BB_REGISTER_TWEAK(Type) \
	inline const ::BBTweak::FRegistration GBBTweakRegistration_##Type( \
		TEXT(#Type), GetGeneratedTypeName<Type>(), &::BBTweak::Private::LoadRegistered<Type>);
