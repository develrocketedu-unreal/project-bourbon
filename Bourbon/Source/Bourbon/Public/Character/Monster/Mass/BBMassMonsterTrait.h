// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "MassEntityTraitBase.h"
#include "BBMassMonsterTrait.generated.h"

/**
 * 
 */
UCLASS()
class BOURBON_API UBBMassMonsterTrait : public UMassEntityTraitBase
{
	GENERATED_BODY()
public:
	// 일반 몬스터에게 필요한 Fragment를 등록한다.
	virtual void BuildTemplate(FMassEntityTemplateBuildContext& BuildContext, const UWorld& World) const override;
};
