#pragma once

#include "CoreMinimal.h"
#include "BBProto.generated.h"

USTRUCT(BlueprintType)
struct BBPROTO_API FBBProto
{
	GENERATED_BODY()

public:
	int32 GetId() const { return Id; }

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Proto", meta = (AllowPrivateAccess = "true"))
	int32 Id = 0;
};
