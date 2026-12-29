#include "Character/Monster/Lagacy/BBMonsterMovementComponent.h"

#include "Bourbon/Generated/Proto/BBMonsterStatsProto.h"
#include "Character/Monster/Lagacy/BBBasicMonsterBase.h"
#include "Character/Monster/Lagacy/BBMonsterCrowdCombatSubsystem.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

// 몬스터 스탯에 있는 추적과 돌진 설정만 검증한 뒤 한 번에 적용한다.
bool UBBMonsterMovementComponent::TryApplyMovementData(const FBBMonsterStatsProto& Stats)
{
	// 단순히 이동을 멈춘 몬스터는 전투 중일 수 있으므로 풀 대기 중에만 재설정을 허용한다.
	if (HasBegunPlay() && !bPausedForPool) return false;

	// 0으로 추적이나 돌진을 끌 수 있으므로 음수와 유한하지 않은 값만 거부한다.
	for (const float Value : {Stats.GetMoveSpeed(), Stats.GetStopDistance(), Stats.GetChargeSpeed(), Stats.GetChargeDistance()})
	{
		if (!FMath::IsFinite(Value) || Value < 0.0f) return false;
	}

	// 정지 오차, 이격, 포위 예약과 낙하는 이동 컴포넌트의 공통 설정을 유지한다.
	MoveSpeed = Stats.GetMoveSpeed();
	StopDistance = Stats.GetStopDistance();
	ChargeSpeed = Stats.GetChargeSpeed();
	ChargeDistance = Stats.GetChargeDistance();
	return true;
}

// 수직 이동을 허용하고 추적을 담당하는 몬스터만 격자에 등록한다.
void UBBMonsterMovementComponent::BeginPlay()
{
	// 기존 블루프린트의 평면 고정 설정이 남아 있어도 낙하할 수 있어야 한다.
	SetPlaneConstraintEnabled(false);
	Super::BeginPlay();
	if (!bPausedForPool)
		RegisterWithCrowd();
}

// 레벨에서 제거된 몬스터가 주변 검색에 남거나 재진입 시 돌진을 이어가지 않게 한다.
void UBBMonsterMovementComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnregisterAndResetMovement();
	Super::EndPlay(EndPlayReason);
}

// 풀로 돌아갈 때 격자와 공격 자리에서 빠지고 이동을 멈춘다.
void UBBMonsterMovementComponent::PauseForPool()
{
	if (bPausedForPool) return;

	// 비활성화 이벤트가 실행되기 전에 이전 스폰의 이동 상태를 모두 비운다.
	bPausedForPool = true;
	UnregisterAndResetMovement();
	Deactivate();
}

// 풀에서 꺼낸 몬스터를 새 위치에 등록하고 이동을 다시 시작한다.
void UBBMonsterMovementComponent::ResumeFromPool()
{
	if (!bPausedForPool || !HasBegunPlay()) return;

	// 활성화 이벤트가 실행될 때 이미 새 위치에서 주변 몬스터를 검색할 수 있게 한다.
	bPausedForPool = false;
	RegisterWithCrowd();
	Activate(true);
}

// 시야 밖에서는 이동과 액터 틱 간격을 늘리고 복귀하거나 돌진하면 원래 간격을 사용한다.
void UBBMonsterMovementComponent::ApplySimulationLOD(bool bOffscreen)
{
	const bool bCharging = bOffscreen && IsCharging();
	if (bOffscreen == bWasOffscreen && bCharging == bWasCharging)
		return;

	// 시야를 벗어난 채 돌진해도 처음 저장한 이동 설정을 덮어쓰지 않는다.
	if (!bWasOffscreen)
	{
		NormalTickInterval = GetComponentTickInterval();
		NormalActorTickInterval = IsValid(PawnOwner) ? PawnOwner->GetActorTickInterval() : 0.0f;
		bRestoreUpdateOnlyIfRendered = bUpdateOnlyIfRendered;
	}

	// 메시가 숨겨져도 추적과 돌진 중에는 렌더링 시각 때문에 이동을 건너뛰지 않는다.
	bWasOffscreen = bOffscreen;
	bWasCharging = bCharging;
	bUpdateOnlyIfRendered = !bOffscreen && bRestoreUpdateOnlyIfRendered;

	// 호스트의 시야에 따라 다른 플레이어의 전투가 느려지지 않도록 단독 플레이에서만 간격을 늘린다.
	const bool bReduceTicks = bOffscreen && !bCharging && GetWorld()->IsNetMode(NM_Standalone);
	const float Interval = FMath::IsFinite(OffscreenTickInterval) ? FMath::Clamp(OffscreenTickInterval, 0.01f, 1.0f) : 0.1f;
	const float TargetInterval = bReduceTicks ? FMath::Max(Interval, NormalTickInterval) : NormalTickInterval;

	// 간격이 바뀔 때만 남은 대기를 갱신해 매 프레임 다음 틱이 밀리지 않도록 한다.
	if (GetComponentTickInterval() != TargetInterval)
		SetComponentTickIntervalAndCooldown(TargetInterval);

	// 기본 Pawn 틱은 꺼져 있지만 파생 블루프린트에서 사용하는 경우 같은 기준을 적용한다.
	if (IsValid(PawnOwner) && PawnOwner->PrimaryActorTick.bCanEverTick)
	{
		const float ActorInterval = bReduceTicks ? FMath::Max(Interval, NormalActorTickInterval) : NormalActorTickInterval;
		if (PawnOwner->GetActorTickInterval() != ActorInterval)
			PawnOwner->PrimaryActorTick.UpdateTickIntervalAndCoolDown(ActorInterval);
	}
}

// 처음 등장하거나 풀에서 복귀한 몬스터를 현재 위치의 전투 격자에 등록한다.
void UBBMonsterMovementComponent::RegisterWithCrowd()
{
	ABBBasicMonsterBase* Monster = Cast<ABBBasicMonsterBase>(GetOwner());
	if (!IsValid(Monster) || !Monster->HasAuthority()) return;

	// 같은 월드에서 근처 몬스터 조회와 공격 자리 예약을 함께 처리한다.
	if (UBBMonsterCrowdCombatSubsystem* Combat = GetWorld()->GetSubsystem<UBBMonsterCrowdCombatSubsystem>())
	{
		CrowdCombat = Combat;
		Combat->RegisterMonster(Monster);
	}
}

// 월드 이탈과 풀 반환 시 격자 등록과 진행 중인 이동을 함께 정리한다.
void UBBMonsterMovementComponent::UnregisterAndResetMovement()
{
	// 충돌 콜백에서 즉시 재사용하더라도 이전 스윕이 속도나 격자 위치를 덮어쓰지 않게 한다.
	bMovementInterrupted = true;

	// 등록 해제 시 월드의 예약도 반환되므로 컴포넌트에는 로컬 상태만 정리한다.
	if (UBBMonsterCrowdCombatSubsystem* Combat = CrowdCombat.Get())
		Combat->UnregisterMonster(Cast<ABBBasicMonsterBase>(GetOwner()));

	CrowdCombat.Reset();
	ResetAttackSlotState();
	NearbyMonsters.Reset();
	ChargeDirection = FVector::ZeroVector;
	RemainingChargeDistance = 0.0;
	ChargeStartTime = 0.0;
	ApplySimulationLOD(false);
	StopMovementImmediately();
}

// 비활성 상태에서는 틱이 없으므로 이 시점에 예약을 직접 반환한다.
void UBBMonsterMovementComponent::Deactivate()
{
	Super::Deactivate();
	if (!IsActive())
		ReleaseAttackSlot();
}

// 현재 이동 상태에 맞는 수평 최대 속도를 반환한다.
float UBBMonsterMovementComponent::GetMaxSpeed() const
{
	const float Speed = IsCharging() ? ChargeSpeed : MoveSpeed;
	if (!FMath::IsFinite(Speed)) return 0.0f;
	return FMath::Max(Speed, 0.0f);
}

// 추적 또는 돌진 후 중력을 적용하고 격자 위치를 갱신한다.
void UBBMonsterMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	// 풀에서 복귀해도 중단된 틱을 이어서 처리하지 않고 다음 틱부터 새로 이동한다.
	if (bPausedForPool) return;
	bMovementInterrupted = false;
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (bMovementInterrupted) return;

	// 권한이 있는 몬스터만 캡슐을 이동하며 속도 계산에 유효한 시간만 사용한다.
	if (!IsValid(PawnOwner) || !PawnOwner->HasAuthority() || !IsValid(UpdatedComponent) || ShouldSkipUpdate(DeltaTime))
	{
		ReleaseAttackSlot();
		return;
	}
	if (!FMath::IsFinite(DeltaTime) || DeltaTime <= 0.0f)
		return;

	// 사망 시에는 중력만 유지하고 즉시 다른 몬스터가 빈자리에 들어올 수 있게 한다.
	ABBBasicMonsterBase* Monster = Cast<ABBBasicMonsterBase>(PawnOwner);
	if (Monster && !Monster->IsAlive())
	{
		ReleaseAttackSlot();
		RemainingChargeDistance = 0.0;
		Velocity.X = 0.0;
		Velocity.Y = 0.0;
	}
	else if (IsCharging())
		MoveCharge(DeltaTime);
	else
		MoveTowardsPlayer(DeltaTime);

	// 충돌 이벤트에서 대상이 제거되거나 풀로 돌아갈 수 있으므로 각 스윕 뒤에 다시 확인한다.
	if (bMovementInterrupted || !IsValid(UpdatedComponent) || !IsValid(PawnOwner))
		return;
	ApplyGravity(DeltaTime);
	if (bMovementInterrupted || !IsValid(UpdatedComponent) || !IsValid(PawnOwner))
		return;

	// 돌진이 끝나거나 사망하면 마지막 시야 판정에 맞춰 추적 간격을 돌려놓는다.
	if (bWasCharging && !IsCharging())
		ApplySimulationLOD(bWasOffscreen);

	UpdateComponentVelocity();
	if (UBBMonsterCrowdCombatSubsystem* Combat = CrowdCombat.Get())
		Combat->UpdateMonsterCell(Monster);
}

// 공격 시점의 목표 위치를 향해 수평 돌진을 시작한다.
bool UBBMonsterMovementComponent::StartCharge(const FVector& TargetLocation)
{
	// 이미 진행 중인 공격을 덮어쓰거나 이동할 수 없는 상태에서 피격을 판정하지 않는다.
	if (bPausedForPool || IsCharging() || !IsActive() || !IsComponentTickEnabled())
		return false;
	if (!IsValid(PawnOwner) || !PawnOwner->HasAuthority()) return false;
	const ABBBasicMonsterBase* Monster = Cast<ABBBasicMonsterBase>(PawnOwner);
	if (Monster && !Monster->IsAlive()) return false;
	if (!IsValid(UpdatedComponent) || TargetLocation.ContainsNaN())
		return false;
	if (!FMath::IsFinite(ChargeSpeed) || ChargeSpeed <= 0.0f)
		return false;
	if (!FMath::IsFinite(ChargeDistance) || ChargeDistance <= 0.0f)
		return false;

	// 돌진이 승인된 경우에만 자리를 비우고 공격 종료 후 현재 위치에서 다시 예약한다.
	ReleaseAttackSlot();

	// 수평 위치가 겹쳤으면 현재 전방으로 돌진하고, 이후에는 플레이어가 이동해도 방향을 유지한다.
	const FVector ToTarget = TargetLocation - UpdatedComponent->GetComponentLocation();
	const FVector Forward = UpdatedComponent->GetForwardVector().GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	ChargeDirection = ToTarget.GetSafeNormal2D(UE_SMALL_NUMBER, Forward);
	RemainingChargeDistance = ChargeDistance;

	// 시야 밖에서도 다음 추적 틱을 기다리지 않고 돌진 간격을 적용한다.
	ChargeStartTime = GetWorld()->GetTimeSeconds();
	ApplySimulationLOD(bWasOffscreen);
	return true;
}

// 남은 거리를 기준으로 이동과 피격 판정에 같은 돌진 상태를 제공한다.
bool UBBMonsterMovementComponent::IsCharging() const
{
	return RemainingChargeDistance > 0.0;
}

// 정해진 거리까지만 돌진하고 벽에 막히면 수평 이동만 종료한다.
void UBBMonsterMovementComponent::MoveCharge(float DeltaTime)
{
	// 첫 틱에 누적된 추적 대기 시간은 돌진 거리에서 제외하고 중력에는 그대로 반영한다.
	const UWorld* World = GetWorld();
	const double ChargeElapsed = FMath::Max<double>(World->GetTimeSeconds() - ChargeStartTime, World->GetDeltaSeconds()) * PawnOwner->CustomTimeDilation;
	const double ChargeDelta = FMath::Min<double>(DeltaTime, ChargeElapsed);

	// 돌진 도중 속도를 0으로 바꿔도 돌진 상태가 계속 남지 않도록 한다.
	const double Speed = GetMaxSpeed();
	const double StepDistance = FMath::Min(Speed * ChargeDelta, RemainingChargeDistance);
	FHitResult Hit;
	if (StepDistance > 0.0)
		SafeMoveUpdatedComponent(ChargeDirection * StepDistance, ChargeDirection.ToOrientationQuat(), true, Hit);
	if (bMovementInterrupted) return;

	// 마지막 이동 구간의 오버랩도 공격으로 처리할 수 있도록 스윕이 끝난 뒤 거리를 차감한다.
	RemainingChargeDistance = Hit.bBlockingHit || StepDistance <= 0.0 ? 0.0 : RemainingChargeDistance - StepDistance;
	Velocity.X = IsCharging() ? ChargeDirection.X * Speed : 0.0;
	Velocity.Y = IsCharging() ? ChargeDirection.Y * Speed : 0.0;
}

// 수평 이동과 별개로 중력을 적용하고 착지 시 낙하를 멈춘다.
void UBBMonsterMovementComponent::ApplyGravity(float DeltaTime)
{
	// 에디터 설정으로 중력이 역전되거나 최대 낙하 속도를 초과하지 않게 한다.
	const double Scale = FMath::IsFinite(GravityScale) ? FMath::Max(GravityScale, 0.0f) : 0.0f;
	const double FallSpeedLimit = FMath::IsFinite(MaxFallSpeed) ? FMath::Max(MaxFallSpeed, 0.0f) : 0.0f;
	const double PreviousSpeedZ = FMath::Max(Velocity.Z, -FallSpeedLimit);
	Velocity.Z = FMath::Max(PreviousSpeedZ + GetGravityZ() * Scale * DeltaTime, -FallSpeedLimit);

	// 프레임 전후의 평균 속도로 캡슐을 수직 이동해 바닥을 통과하지 않도록 한다.
	const double StepZ = (PreviousSpeedZ + Velocity.Z) * 0.5 * DeltaTime;
	if (StepZ == 0.0) return;

	FHitResult Hit;
	SafeMoveUpdatedComponent(FVector(0.0, 0.0, StepZ), UpdatedComponent->GetComponentQuat(), true, Hit);
	if (bMovementInterrupted) return;
	if (Hit.bBlockingHit && Hit.Normal.Z * StepZ < 0.0)
		Velocity.Z = 0.0;
}

// 월드에 자리를 반환하고 다음 대상에게 이전 예약이나 재시도 제한을 넘기지 않는다.
void UBBMonsterMovementComponent::ReleaseAttackSlot()
{
	if (ReservedSlotIndex != INDEX_NONE)
	{
		if (UBBMonsterCrowdCombatSubsystem* Combat = CrowdCombat.Get())
			Combat->ReleaseSlot(Cast<ABBBasicMonsterBase>(GetOwner()));
	}

	ResetAttackSlotState();
}

// 자리 반환이나 등록 해제 후 이 컴포넌트에 남은 예약 정보를 비운다.
void UBBMonsterMovementComponent::ResetAttackSlotState()
{
	SlotTarget.Reset();
	ReservedSlotIndex = INDEX_NONE;
	BlockedSlotIndex = INDEX_NONE;
	SlotRetryRemaining = 0.0f;
	SlotStallElapsed = 0.0f;
	PreviousSlotDistance = 0.0;
}

// 빈자리를 선점하고, 장시간 접근하지 못한 자리는 다른 몬스터에게 양보한다.
bool UBBMonsterMovementComponent::TryGetAttackSlot(APawn* PlayerPawn, const FVector& FromPlayer, double Radius, float DeltaTime, FVector& OutSlotDirection)
{
	UBBMonsterCrowdCombatSubsystem* Combat = CrowdCombat.Get();
	if (!Combat) return false;

	// 플레이어가 교체되면 이전 대기 시간을 무시하고 즉시 새로 예약한다.
	if (SlotTarget.Get() != PlayerPawn)
	{
		ReleaseAttackSlot();
		SlotTarget = PlayerPawn;
	}

	// 만석일 때 외곽의 모든 몬스터가 매 프레임 자리를 검색하지 않게 한다.
	SlotRetryRemaining = FMath::Max(0.0f, SlotRetryRemaining - DeltaTime);
	if (SlotRetryRemaining > 0.0f) return false;

	const float RetryDelay = FMath::IsFinite(SlotRetryInterval) ? FMath::Max(0.05f, SlotRetryInterval) : 0.25f;
	int32 NewSlotIndex = INDEX_NONE;
	if (!Combat->TryReserveSlot(Cast<ABBBasicMonsterBase>(PawnOwner), PlayerPawn, BlockedSlotIndex, NewSlotIndex, OutSlotDirection))
	{
		// 대체 위치가 없으면 다음 검색에서는 이전 자리도 다시 허용한다.
		ReservedSlotIndex = INDEX_NONE;
		BlockedSlotIndex = INDEX_NONE;
		SlotRetryRemaining = RetryDelay;
		return false;
	}

	// 플레이어가 멀어진 뒤 다시 따라붙는 경우도 진행으로 보도록 직전 프레임과 비교한다.
	const double DistanceToSlot = (OutSlotDirection * Radius - FromPlayer).Size();
	const double Tolerance = FMath::IsFinite(StopDistanceTolerance) ? FMath::Clamp<double>(StopDistanceTolerance, 0.0, Radius) : 0.0;
	if (NewSlotIndex != ReservedSlotIndex || DistanceToSlot <= Tolerance || DistanceToSlot < PreviousSlotDistance - UE_KINDA_SMALL_NUMBER)
		SlotStallElapsed = 0.0f;
	else
		SlotStallElapsed += DeltaTime;

	PreviousSlotDistance = DistanceToSlot;
	ReservedSlotIndex = NewSlotIndex;
	BlockedSlotIndex = INDEX_NONE;
	const float StallLimit = FMath::IsFinite(SlotStallTime) ? FMath::Max(0.1f, SlotStallTime) : 2.0f;
	if (SlotStallElapsed >= StallLimit)
	{
		// 막힌 자리를 즉시 재선점하지 않도록 한 번은 다른 방향을 찾는다.
		Combat->ReleaseSlot(Cast<ABBBasicMonsterBase>(PawnOwner));
		BlockedSlotIndex = ReservedSlotIndex;
		ReservedSlotIndex = INDEX_NONE;
		SlotRetryRemaining = RetryDelay;
		return false;
	}

	return true;
}

// 예약 방향이 멀면 바깥 원을 따라 돌고, 진입할 각도가 되면 자리로 곧장 이동한다.
FVector UBBMonsterMovementComponent::CalculateSlotStep(const FVector& FromPlayer, const FVector& SlotDirection, double Radius, double Spacing, double MaxStep) const
{
	const double Distance = FromPlayer.Size();
	const FVector Outward = FromPlayer.GetSafeNormal2D(UE_SMALL_NUMBER, SlotDirection);
	const FVector ToSlot = SlotDirection * Radius - FromPlayer;

	// 이격을 끈 경우에도 작은 방향 오차는 직선 접근으로 해소한다.
	const double DirectionGap = (SlotDirection - Outward).Size() * Radius;
	const double EntryWidth = FMath::Clamp(Spacing * 0.5, Radius * 0.1, Radius);
	if (DirectionGap <= EntryWidth || Distance <= UE_KINDA_SMALL_NUMBER)
		return ToSlot.GetClampedToMaxSize(MaxStep);

	// 정반대에서 부동소수점 오차로 좌우가 바뀌지 않도록 같은 쪽을 선택한다.
	const FVector Tangent(-Outward.Y, Outward.X, 0.0);
	const double Side = FVector::DotProduct(Tangent, SlotDirection);
	const double Alignment = FVector::DotProduct(Outward, SlotDirection);
	const double Angle = Alignment < 0.0 && FMath::IsNearlyZero(Side) ? UE_DOUBLE_PI : FMath::Atan2(Side, Alignment);
	const double TurnStep = FMath::Clamp(Angle * Distance, -MaxStep, MaxStep);

	// 앞줄을 가로지르지 않도록 몬스터 한 마리 간격을 두고 접선 방향으로 이동한다.
	const double RadialStep = FMath::Clamp(Radius + Spacing - Distance, -MaxStep, MaxStep);
	return (Tangent * TurnStep + Outward * RadialStep).GetClampedToMaxSize(MaxStep);
}

// 예약 범위 안에서 포위 위치를 찾고, 자리가 없으면 외곽에서 간격을 유지한다.
void UBBMonsterMovementComponent::MoveTowardsPlayer(float DeltaTime)
{
	// 목표가 사라지거나 수평 이동이 정지해도 이전 낙하 속도는 보존한다.
	Velocity.X = 0.0;
	Velocity.Y = 0.0;
	const double MaxStep = static_cast<double>(GetMaxSpeed()) * DeltaTime;
	if (MaxStep <= 0.0)
	{
		ReleaseAttackSlot();
		return;
	}

	const FVector StartLocation = UpdatedComponent->GetComponentLocation();
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	const bool bHasPlayer = IsValid(PlayerPawn) && PlayerPawn != PawnOwner;
	FVector Facing = UpdatedComponent->GetForwardVector().GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	FVector DesiredStep = FVector::ZeroVector;
	double MaxApproach = MaxStep;
	if (bHasPlayer)
	{
		// 수평 좌표가 일치하면 현재 바라보는 방향의 반대로 빠져나온다.
		FVector FromPlayer = StartLocation - PlayerPawn->GetActorLocation();
		FromPlayer.Z = 0.0;
		const double Distance = FromPlayer.Size();
		Facing = (-FromPlayer).GetSafeNormal2D(UE_SMALL_NUMBER, Facing);
		const double TargetDistance = FMath::IsFinite(StopDistance) ? FMath::Max(StopDistance, 0.0f) : 0.0;
		const double Tolerance = FMath::IsFinite(StopDistanceTolerance) ? FMath::Clamp<double>(StopDistanceTolerance, 0.0, TargetDistance) : 0.0;
		const double Spacing = FMath::IsFinite(SeparationDistance) ? FMath::Clamp(SeparationDistance, 0.0f, UBBMonsterCrowdCombatSubsystem::MaxSearchRadius) : 0.0;
		const double WaitRadius = FMath::Max<double>(TargetDistance + Spacing, FMath::IsFinite(WaitingDistance) ? WaitingDistance : 0.0f);
		const double ReserveRadius = FMath::Max<double>(WaitRadius + Tolerance, FMath::IsFinite(ReservationDistance) ? ReservationDistance : 0.0f);

		// 경계에서 플레이어가 조금 움직일 때마다 예약과 반환이 반복되지 않도록 여유를 둔다.
		const double Range = ReserveRadius + (ReservedSlotIndex != INDEX_NONE ? Tolerance : 0.0);
		const bool bInRange = bUseAttackSlots && CrowdCombat.IsValid() && TargetDistance > 0.0 && Distance <= Range;
		if (!bInRange)
			ReleaseAttackSlot();

		FVector SlotDirection;
		double DistanceError = Distance - TargetDistance;
		if (bInRange && TryGetAttackSlot(PlayerPawn, FromPlayer, TargetDistance, DeltaTime, SlotDirection))
		{
			DesiredStep = CalculateSlotStep(FromPlayer, SlotDirection, TargetDistance, Spacing, MaxStep);
		}
		else
		{
			// 만석이면 외곽에서 기다리고 범위 밖에서는 기존 직선 추적을 유지한다.
			if (bInRange)
				DistanceError = Distance - WaitRadius;
			if (FMath::Abs(DistanceError) > Tolerance)
				DesiredStep = Facing * FMath::Clamp(DistanceError, -MaxStep, MaxStep);
		}

		// 다른 몬스터에게 밀려도 플레이어와의 최소 거리를 우선한다.
		MaxApproach = FMath::Max(DistanceError + Tolerance, -MaxStep);
	}
	else
		ReleaseAttackSlot();

	FVector Step = AdjustForNearbyMonsters(DesiredStep, MaxStep);
	const double Approach = FVector::DotProduct(Step, Facing);
	if (Approach > MaxApproach)
		Step -= Facing * (Approach - MaxApproach);

	Step = Step.GetClampedToMaxSize(MaxStep);
	if (Step.IsNearlyZero()) return;

	// 뒷걸음질하거나 옆으로 비킬 때도 플레이어를 바라보며 벽을 통과하지 않는다.
	FHitResult Hit;
	SafeMoveUpdatedComponent(Step, Facing.ToOrientationQuat(), true, Hit);
	if (bMovementInterrupted || !IsValid(UpdatedComponent) || Hit.bBlockingHit)
		return;

	const FVector ActualStep = UpdatedComponent->GetComponentLocation() - StartLocation;
	Velocity.X = ActualStep.X / DeltaTime;
	Velocity.Y = ActualStep.Y / DeltaTime;
}

// 주변 셀의 몬스터와 간격을 유지하도록 수평 이동량을 조정한다.
FVector UBBMonsterMovementComponent::AdjustForNearbyMonsters(const FVector& DesiredStep, double MaxStep)
{
	const UBBMonsterCrowdCombatSubsystem* Combat = CrowdCombat.Get();
	if (!Combat || !FMath::IsFinite(SeparationStrength) || SeparationStrength <= 0.0f)
		return DesiredStep;
	if (!FMath::IsFinite(SeparationDistance) || SeparationDistance <= 0.0f || !FMath::IsFinite(SearchRadius))
		return DesiredStep;

	// 한 프레임 이동 후 이격 거리 안으로 들어올 수 있는 이웃까지 조회한다.
	const float Spacing = FMath::Min(SeparationDistance, UBBMonsterCrowdCombatSubsystem::MaxSearchRadius);
	const double RequiredRadius = FMath::Max<double>(SearchRadius, Spacing + MaxStep);
	const float QueryRadius = static_cast<float>(FMath::Min<double>(RequiredRadius, UBBMonsterCrowdCombatSubsystem::MaxSearchRadius));
	const ABBBasicMonsterBase* Monster = Cast<ABBBasicMonsterBase>(PawnOwner);
	Combat->GetNearbyMonsters(Monster, QueryRadius, NearbyMonsters);
	const FVector Location = UpdatedComponent->GetComponentLocation();
	FVector Step = DesiredStep;
	FVector Separation = FVector::ZeroVector;
	for (const ABBBasicMonsterBase* OtherMonster : NearbyMonsters)
	{
		if (!OtherMonster->IsAlive()) continue;

		FVector Away = Location - OtherMonster->GetActorLocation();
		Away.Z = 0.0;
		const double Distance = Away.Size();
		if (Distance >= Spacing + MaxStep) continue;

		// 외곽 대기자 쪽에서만 이격하도록 해 예약자의 진입로를 막지 않게 한다.
		if (ReservedSlotIndex != INDEX_NONE)
		{
			const UBBMonsterMovementComponent* OtherMovement = Cast<UBBMonsterMovementComponent>(OtherMonster->GetMovementComponent());
			if (OtherMovement && OtherMovement->SlotTarget.IsValid() && OtherMovement->ReservedSlotIndex == INDEX_NONE)
				continue;
		}

		// 같은 지점에서 스폰되면 개체 쌍마다 다른 축을 정하고 서로 반대쪽으로 밀어낸다.
		if (Distance <= UE_KINDA_SMALL_NUMBER)
		{
			const uint32 SelfId = PawnOwner->GetUniqueID();
			const uint32 OtherId = OtherMonster->GetUniqueID();
			const uint32 PairHash = HashCombine(FMath::Min(SelfId, OtherId), FMath::Max(SelfId, OtherId));
			Away = FRotator(0.0, PairHash % 360u, 0.0).Vector();
			if (SelfId > OtherId)
				Away = -Away;
		}
		else
			Away /= Distance;

		// 이웃 쪽으로 파고드는 성분만 줄여 옆으로 이동할 여지를 남긴다.
		const double Approach = -FVector::DotProduct(Step, Away);
		const double Gap = FMath::Max(Distance - Spacing, 0.0);
		if (Approach > Gap)
		{
			Step += Away * (Approach - Gap);
			// 정확히 일렬이면 남는 이동 성분이 없으므로 옆으로 한 걸음 비킨다.
			if (Step.IsNearlyZero())
				Step = FVector(-Away.Y, Away.X, 0.0) * Approach;
		}

		// 목표 거리보다 가까울수록 더 강하게 밀어내며 모든 이웃의 영향을 합산한다.
		if (Distance < Spacing)
			Separation += Away * (1.0 - Distance / Spacing);
	}

	// 조회용 배열의 공간만 재사용하고 다음 프레임까지 개체 참조를 보관하지 않는다.
	NearbyMonsters.Reset();
	const double PushDistance = FMath::Min(MaxStep * SeparationStrength, Spacing * 0.5);
	return Step + Separation * PushDistance;
}
