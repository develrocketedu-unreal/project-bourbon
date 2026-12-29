#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineBaseTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/ObjectKey.h"
#include "BBMonsterCrowdCombatSubsystem.generated.h"

class ABBBasicMonsterBase;
class APawn;
class FBBMonsterLODDebugCamera;

// 월드의 몬스터가 서로 간격을 유지하고 플레이어를 포위하도록 격자와 공격 자리를 관리한다.
UCLASS(Config = Game)
class BOURBON_API UBBMonsterCrowdCombatSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static constexpr float MaxSearchRadius = 1000.0f;

	// 월드에서 사용할 셀 크기와 플레이어 주위의 공격 자리 방향을 확정한다.
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// 월드가 종료되면 카메라 갱신 후 실행하던 시야 판정을 해제한다.
	virtual void Deinitialize() override;

	// 몬스터를 현재 위치의 셀에 한 번만 등록한다.
	void RegisterMonster(ABBBasicMonsterBase* Monster);

	// 월드를 떠나는 몬스터의 공격 자리를 반환하고 격자에서 제거한다.
	void UnregisterMonster(ABBBasicMonsterBase* Monster);

	// 몬스터가 셀 경계를 넘었을 때만 예약을 유지한 채 소속을 옮긴다.
	void UpdateMonsterCell(ABBBasicMonsterBase* Monster);

	// 수평 탐색 반경 안에 있는 다른 몬스터로 결과 배열을 채운다.
	void GetNearbyMonsters(const ABBBasicMonsterBase* Monster, float SearchRadius, TArray<ABBBasicMonsterBase*>& OutMonsters) const;

	// 기존 예약을 유지하거나 제외한 자리를 빼고 가장 가까운 빈자리를 예약한다.
	bool TryReserveSlot(ABBBasicMonsterBase* Monster, APawn* PlayerPawn, int32 ExcludedSlotIndex, int32& OutSlotIndex, FVector& OutSlotDirection);

	// 요청한 몬스터가 소유한 자리만 반환한다.
	void ReleaseSlot(const ABBBasicMonsterBase* Monster);

private:
	// 모든 로컬 카메라의 시야에서 벗어난 몬스터의 표시와 이동 주기를 조정한다.
	void UpdateMonsterLOD(UWorld* TickedWorld, ELevelTick TickType, float DeltaSeconds);

#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	// 명령을 실행한 게임 월드에서만 디버그 카메라를 켜거나 배율을 변경한다.
	static void ConfigureDebugCamera(const TArray<FString>& Args, UWorld* World);

	// 이전 프레임의 렌더 뷰와 디버그 표시를 함께 해제한다.
	void DisableDebugCamera();

	TSharedPtr<FBBMonsterLODDebugCamera, ESPMode::ThreadSafe> DebugCamera;
	FDelegateHandle DebugDrawHandle;
#endif

	struct FBBMonsterAttackSlot
	{
		FVector Direction = FVector::ZeroVector;
		TWeakObjectPtr<ABBBasicMonsterBase> Owner;
	};

	// 월드 좌표를 해당 위치가 속한 셀 좌표로 변환한다.
	FInt64Point GetCell(const FVector& Location) const;

	// 공격 자리와 무관하게 이전 셀의 목록에서 몬스터를 제거한다.
	void RemoveMonsterFromCell(const TObjectKey<ABBBasicMonsterBase>& MonsterKey, const FInt64Point& PreviousCell);

	// 살아 있고 이동을 갱신하는 몬스터만 자리를 점유할 수 있는지 확인한다.
	static bool CanHoldSlot(const ABBBasicMonsterBase* Monster);

	UPROPERTY(Config, EditDefaultsOnly, Category = "Monster|Spatial Grid", meta = (ClampMin = "40.0", ForceUnits = "cm"))
	float CellSize = 120.0f;

	UPROPERTY(Config, EditDefaultsOnly, Category = "Monster|Attack Slots", meta = (ClampMin = "1", ClampMax = "32"))
	int32 SlotCount = 7;

	// 객체를 소유하지 않는 키로 셀과 몬스터를 양방향으로 조회한다.
	double ActiveCellSize = 120.0;
	TMap<FInt64Point, TArray<TObjectKey<ABBBasicMonsterBase>>> MonstersByCell;
	TMap<TObjectKey<ABBBasicMonsterBase>, FInt64Point> CellByMonster;

	// 예약으로 플레이어나 몬스터가 월드에 남지 않도록 약한 참조만 보관한다.
	TWeakObjectPtr<APawn> CurrentPlayer;
	TArray<FBBMonsterAttackSlot> Slots;
};
