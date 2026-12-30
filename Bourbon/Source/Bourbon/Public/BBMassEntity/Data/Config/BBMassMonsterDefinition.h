#pragma once

#include "CoreMinimal.h"
#include "BBMassMonsterDefinition.generated.h"

class AActor;
class UMassEntityConfigAsset;

// 몬스터 종류별로 생성할 엔티티 구성과 바닥 검사에 사용할 캡슐을 지정한다.
USTRUCT(BlueprintType)
struct BOURBON_API FBBMassMonsterDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn")
	TSoftObjectPtr<UMassEntityConfigAsset> EntityConfig;

	// 기존 레벨 호환용이다. Entity Config에 고품질 표현이 지정되어 있으면 그 설정을 우선한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn")
	TSoftClassPtr<AActor> BodyClass;
};
