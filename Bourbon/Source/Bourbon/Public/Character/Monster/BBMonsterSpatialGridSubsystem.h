#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/ObjectKey.h"
#include "BBMonsterSpatialGridSubsystem.generated.h"

class ABBBasicMonsterBase;

// 월드별로 몬스터를 수평 격자에 나누어 근처 개체만 찾는다.
UCLASS(Config = Game)
class BOURBON_API UBBMonsterSpatialGridSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static constexpr float MaxSearchRadius = 1000.0f;

	// 월드가 유지되는 동안 사용할 셀 크기를 확정한다.
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// 몬스터를 현재 위치의 셀에 한 번만 등록한다.
	void RegisterMonster(ABBBasicMonsterBase* Monster);

	// 몬스터를 격자에서 제거하고 비어 있는 셀을 정리한다.
	void UnregisterMonster(ABBBasicMonsterBase* Monster);

	// 몬스터가 셀 경계를 넘었을 때만 소속을 옮긴다.
	void UpdateMonsterCell(ABBBasicMonsterBase* Monster);

	// 수평 탐색 반경 안에 있는 다른 몬스터로 결과 배열을 채운다.
	void GetNearbyMonsters(const ABBBasicMonsterBase* Monster, float SearchRadius, TArray<ABBBasicMonsterBase*>& OutMonsters) const;

private:
	// 월드 좌표를 해당 위치가 속한 셀 좌표로 변환한다.
	FInt64Point GetCell(const FVector& Location) const;

	UPROPERTY(Config, EditDefaultsOnly, Category = "Monster|Spatial Grid", meta = (ClampMin = "40.0", ForceUnits = "cm"))
	float CellSize = 120.0f;

	double ActiveCellSize = 120.0;

	// 객체를 소유하지 않는 키로 셀과 몬스터를 양방향으로 조회한다.
	TMap<FInt64Point, TArray<TObjectKey<ABBBasicMonsterBase>>> MonstersByCell;
	TMap<TObjectKey<ABBBasicMonsterBase>, FInt64Point> CellByMonster;
};
