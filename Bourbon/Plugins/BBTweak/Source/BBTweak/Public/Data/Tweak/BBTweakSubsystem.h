#pragma once

#include "CoreMinimal.h"
#include "Misc/GeneratedTypeName.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BBTweakSubsystem.generated.h"

UCLASS()
class BBTWEAK_API UBBTweakSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	template<typename TTweak>
	const TTweak* Get() const
	{
		const auto* Tweak = TweakMap.Find(GetGeneratedTypeName<TTweak>());

		return Tweak ? static_cast<const TTweak*>(Tweak->Get()) : nullptr;
	}

private:
	TMap<FString, TSharedPtr<const void>> TweakMap;
};
