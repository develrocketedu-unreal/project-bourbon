#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PawnMovementComponent.h"
#include "BBMonsterMovementComponent.generated.h"

class ABBBasicMonsterBase;
class UBBMonsterCrowdCombatSubsystem;
struct FBBMonsterStatsProto;

UCLASS()
class BOURBON_API UBBMonsterMovementComponent : public UPawnMovementComponent
{
	GENERATED_BODY()

public:
	// BeginPlay 전이나 풀 대기 중에 몬스터별 이동과 돌진 값을 적용한다.
	bool TryApplyMovementData(const FBBMonsterStatsProto& Stats);

	// 풀로 돌아갈 때 격자와 공격 자리에서 빠지고 이동을 멈춘다.
	void PauseForPool();

	// 풀에서 꺼낸 몬스터를 새 위치에 등록하고 이동을 다시 시작한다.
	void ResumeFromPool();

	// 시야 밖에서는 이동과 액터 틱 간격을 늘리고 복귀하거나 돌진하면 원래 간격을 사용한다.
	void ApplySimulationLOD(bool bOffscreen);

	// 현재 이동 상태에 맞는 수평 최대 속도를 반환한다.
	virtual float GetMaxSpeed() const override;

	// 추적 또는 돌진 후 중력을 적용하고 격자 위치를 갱신한다.
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// 공격 시점의 목표 위치를 향해 수평 돌진을 시작한다.
	bool StartCharge(const FVector& TargetLocation);

	// 현재 돌진 중인지 반환한다.
	bool IsCharging() const;

	// 이동이 중단되면 다른 몬스터가 빈자리에 진입할 수 있도록 한다.
	virtual void Deactivate() override;

protected:
	// 월드의 군중 전투 서브시스템에 몬스터를 등록한다.
	virtual void BeginPlay() override;

	// 몬스터가 월드에서 사라질 때 격자 등록과 공격 자리, 이동 상태를 정리한다.
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 시야 밖에서도 추적과 충돌을 유지할 이동 갱신 간격이다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|LOD", meta = (ClampMin = "0.01", ClampMax = "1.0", ForceUnits = "s"))
	float OffscreenTickInterval = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Movement", meta = (ClampMin = "0.0", ForceUnits = "cm/s"))
	float MoveSpeed = 300.0f;

	// 캡슐 중심과 플레이어 Pawn 중심 사이에 남겨 둘 수평 거리다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Movement", meta = (ClampMin = "0.0", ForceUnits = "cm"))
	float StopDistance = 100.0f;

	// 목표 거리 앞뒤로 추적과 후퇴를 모두 멈추는 여유를 둔다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Movement", meta = (ClampMin = "0.0", ForceUnits = "cm"))
	float StopDistanceTolerance = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Separation", meta = (ClampMin = "0.0", ClampMax = "1000.0", ForceUnits = "cm"))
	float SearchRadius = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Separation", meta = (ClampMin = "0.0", ClampMax = "1000.0", ForceUnits = "cm"))
	float SeparationDistance = 80.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Separation", meta = (ClampMin = "0.0"))
	float SeparationStrength = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Surround")
	bool bUseAttackSlots = true;

	// 멀리서 접근하는 몬스터가 먼저 자리를 차지하지 않도록 예약 범위를 제한한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Surround", meta = (ClampMin = "0.0", ForceUnits = "cm"))
	float ReservationDistance = 350.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Surround", meta = (ClampMin = "0.0", ForceUnits = "cm"))
	float WaitingDistance = 180.0f;

	// 벽이나 군집에 막혀 이 시간 동안 가까워지지 않으면 다른 자리로 재시도한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Surround", meta = (ClampMin = "0.1", ForceUnits = "s"))
	float SlotStallTime = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Surround", meta = (ClampMin = "0.05", ForceUnits = "s"))
	float SlotRetryInterval = 0.25f;

	// 위치 예약은 공격 티켓과 별개이며 미예약 상태는 INDEX_NONE이다.
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Monster|Surround")
	int32 ReservedSlotIndex = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Charge", meta = (ClampMin = "0.0", ForceUnits = "cm/s"))
	float ChargeSpeed = 1200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Charge", meta = (ClampMin = "0.0", ForceUnits = "cm"))
	float ChargeDistance = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Gravity", meta = (ClampMin = "0.0"))
	float GravityScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Gravity", meta = (ClampMin = "0.0", ForceUnits = "cm/s"))
	float MaxFallSpeed = 4000.0f;

private:
	// 처음 등장하거나 풀에서 복귀한 몬스터를 현재 위치의 전투 격자에 등록한다.
	void RegisterWithCrowd();

	// 월드 이탈과 풀 반환 시 격자 등록과 진행 중인 이동을 함께 정리한다.
	void UnregisterAndResetMovement();

	// 플레이어와의 거리를 유지하면서 주변 몬스터 사이로 이동한다.
	void MoveTowardsPlayer(float DeltaTime);

	// 기존 예약을 유지하거나 가까운 빈자리를 찾아 플레이어 기준 방향을 반환한다.
	bool TryGetAttackSlot(APawn* PlayerPawn, const FVector& FromPlayer, double Radius, float DeltaTime, FVector& OutSlotDirection);

	// 현재 자리를 반환하고 이전 대상에 대한 대기와 우회 상태를 초기화한다.
	void ReleaseAttackSlot();

	// 자리 반환이나 등록 해제 후 이 컴포넌트에 남은 예약 정보를 비운다.
	void ResetAttackSlotState();

	// 플레이어와 앞줄 몬스터를 돌아 예약 위치에 접근할 수평 이동량을 구한다.
	FVector CalculateSlotStep(const FVector& FromPlayer, const FVector& SlotDirection, double Radius, double Spacing, double MaxStep) const;

	// 주변 셀의 몬스터와 간격을 유지하도록 수평 이동량을 조정한다.
	FVector AdjustForNearbyMonsters(const FVector& DesiredStep, double MaxStep);

	// 벽에 막히거나 설정한 거리를 소진할 때까지 고정된 방향으로 이동한다.
	void MoveCharge(float DeltaTime);

	// 수평 이동과 별개로 중력을 적용하고 착지 시 낙하를 멈춘다.
	void ApplyGravity(float DeltaTime);

	FVector ChargeDirection = FVector::ZeroVector;
	double RemainingChargeDistance = 0.0;
	double ChargeStartTime = 0.0;

	// 시야나 돌진 상태가 바뀔 때만 이동 설정을 전환하고 원래 값을 복원한다.
	bool bWasOffscreen = false;
	bool bWasCharging = false;
	bool bRestoreUpdateOnlyIfRendered = false;
	float NormalTickInterval = 0.0f;
	float NormalActorTickInterval = 0.0f;

	// 일반 이동 정지와 풀 대기를 구분하고, 같은 틱에 재사용돼도 이전 스윕 결과를 버린다.
	bool bPausedForPool = false;
	bool bMovementInterrupted = false;

	// 같은 월드의 격자와 공격 자리를 하나의 서브시스템에서 조회한다.
	TWeakObjectPtr<UBBMonsterCrowdCombatSubsystem> CrowdCombat;
	TWeakObjectPtr<APawn> SlotTarget;
	int32 BlockedSlotIndex = INDEX_NONE;
	float SlotRetryRemaining = 0.0f;
	float SlotStallElapsed = 0.0f;
	double PreviousSlotDistance = 0.0;

	// 근처 몬스터 목록은 한 번의 이격 계산 동안만 사용한다.
	TArray<ABBBasicMonsterBase*> NearbyMonsters;
};
