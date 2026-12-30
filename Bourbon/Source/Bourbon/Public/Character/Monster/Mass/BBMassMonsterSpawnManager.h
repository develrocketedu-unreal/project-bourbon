// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Mass/EntityHandle.h"
#include "Bourbon/Generated/Proto/BBProtoEnums.h"
#include "BBMassMonsterSpawnManager.generated.h"

class UMassEntityConfigAsset;
struct FBBMonsterStatsProto;

// 몬스터 종류별 엔티티 설정과 표현 액터 클래스를 관리한다.
USTRUCT(BlueprintType)
struct BOURBON_API FBBMassMonsterDefinition
{
	GENERATED_BODY()

	// 몬스터 생성에 사용할 Mass Entity Config
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn")
	TObjectPtr<UMassEntityConfigAsset> EntityConfig = nullptr;

	// 3단계에서 사용할 표현 및 충돌용 액터 클래스
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn")
	TSubclassOf<AActor> BodyClass;
};

UCLASS(Blueprintable)
class BOURBON_API ABBMassMonsterSpawnManager : public AActor
{
	GENERATED_BODY()

public:
	// 소환 매니저의 기본 설정을 초기화한다.
	ABBMassMonsterSpawnManager();

	// 지정한 스탯과 위치로 몬스터 엔티티를 생성한다.
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Monster|Spawn")
	FMassEntityHandle SpawnMonster(int32 StatsId, const FTransform& SpawnTransform);

	// 현재 매니저가 소환한 유효한 몬스터인지 확인한다.
	UFUNCTION(BlueprintPure, Category = "Monster|Spawn")
	bool IsSpawnedMonster(FMassEntityHandle Handle) const;

protected:
	// 몬스터 종류별 생성 설정
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Spawn")
	TMap<EBBMonsterType, FBBMassMonsterDefinition> MonsterDefinitions;

private:
	// 현재 소환 요청을 처리할 수 있는 상태인지 확인한다.
	bool CanSpawnMonsters() const;

	// 스탯 테이블과 몬스터 생성 설정을 조회한다.
	bool TryGetSpawnData(int32 StatsId, FBBMonsterStatsProto& OutStats, FBBMassMonsterDefinition& OutDefinition) const;

	// 엔티티를 생성하고 위치와 전투 및 이동 데이터를 초기화한다.
	FMassEntityHandle CreateMonsterEntity(const UMassEntityConfigAsset& Config, const FBBMonsterStatsProto& Stats, const FTransform& SpawnTransform);

	// 현재 매니저가 소환한 엔티티 목록
	TSet<FMassEntityHandle> SpawnedMonsters;

	// 전체 회수 도중 이전 소환 요청이 등록되는 것을 방지한다.
	uint32 DespawnGeneration = 0;

	// 전체 회수 진행 상태
	bool bIsClearingMonsters = false;
};