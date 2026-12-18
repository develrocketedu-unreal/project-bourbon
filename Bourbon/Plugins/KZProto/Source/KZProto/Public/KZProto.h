#pragma once

#include "CoreMinimal.h"
#include "KZProto.generated.h"

USTRUCT(BlueprintType)
struct KZPROTO_API FKZProto
{
	GENERATED_BODY()

public:
	int32 GetNum() const { return Num; }

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Proto", meta = (AllowPrivateAccess = "true"))
	int32 Num = 0;
};
