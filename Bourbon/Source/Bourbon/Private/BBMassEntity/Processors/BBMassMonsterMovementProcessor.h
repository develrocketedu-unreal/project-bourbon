// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "MassProcessor.h"
#include "MassEntityQuery.h"
#include "BBMassMonsterMovementProcessor.generated.h"

/**
 * 
 */
UCLASS()
class UBBMassMonsterMovementProcessor : public UMassProcessor
{
	GENERATED_BODY()
public:
	UBBMassMonsterMovementProcessor();
	
protected:
	//이동용 프래그먼트 등록
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	//이동 처리
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
	FMassEntityQuery EntityQuery;
};
