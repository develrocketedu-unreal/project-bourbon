#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "BBMonsterAttackSlotSubsystem.generated.h"

class ABBBasicMonsterBase;
class APawn;

// 월드의 몬스터가 0번 플레이어 주위의 공격 자리를 공유한다.
UCLASS(Config = Game)
class BOURBON_API UBBMonsterAttackSlotSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	// 플레이어를 중심으로 한 원 위에 균등한 간격으로 자리 방향을 준비한다.
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// 기존 예약을 유지하거나 제외한 자리를 빼고 가장 가까운 빈자리를 예약한다.
	bool TryReserveSlot(ABBBasicMonsterBase* Monster, APawn* PlayerPawn, int32 ExcludedSlotIndex, int32& OutSlotIndex, FVector& OutSlotDirection);

	// 요청한 몬스터가 소유한 자리만 반환한다.
	void ReleaseSlot(const ABBBasicMonsterBase* Monster);

private:
	struct FBBMonsterAttackSlot
	{
		FVector Direction = FVector::ZeroVector;
		TWeakObjectPtr<ABBBasicMonsterBase> Owner;
	};

	// 살아 있고 이동을 갱신하는 몬스터만 자리를 점유할 수 있는지 확인한다.
	static bool CanHoldSlot(const ABBBasicMonsterBase* Monster);

	UPROPERTY(Config, EditDefaultsOnly, Category = "Monster|Attack Slots", meta = (ClampMin = "1", ClampMax = "32"))
	int32 SlotCount = 7;

	TWeakObjectPtr<APawn> CurrentPlayer;
	TArray<FBBMonsterAttackSlot> Slots;
};
