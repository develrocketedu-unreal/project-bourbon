#include "Character/Monster/BBMonsterMovementComponent.h"

#include "Character/Monster/BBBasicMonsterBase.h"
#include "Character/Monster/BBMonsterSpatialGridSubsystem.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

// 수직 이동을 허용하고 추적을 담당하는 몬스터만 격자에 등록한다.
void UBBMonsterMovementComponent::BeginPlay()
{
	// 기존 블루프린트의 평면 고정 설정이 남아 있어도 낙하할 수 있어야 한다.
	SetPlaneConstraintEnabled(false);
	Super::BeginPlay();

	ABBBasicMonsterBase* Monster = Cast<ABBBasicMonsterBase>(GetOwner());
	if (!IsValid(Monster) || !Monster->HasAuthority())
		return;

	if (UBBMonsterSpatialGridSubsystem* Grid = GetWorld()->GetSubsystem<UBBMonsterSpatialGridSubsystem>())
	{
		SpatialGrid = Grid;
		Grid->RegisterMonster(Monster);
	}
}

// 레벨에서 제거된 몬스터가 주변 검색에 남거나 재진입 시 돌진을 이어가지 않게 한다.
void UBBMonsterMovementComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UBBMonsterSpatialGridSubsystem* Grid = SpatialGrid.Get())
		Grid->UnregisterMonster(Cast<ABBBasicMonsterBase>(GetOwner()));

	SpatialGrid.Reset();
	RemainingChargeDistance = 0.0;
	StopMovementImmediately();
	Super::EndPlay(EndPlayReason);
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
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// 권한이 있는 몬스터만 캡슐을 이동하며 속도 계산에 유효한 시간만 사용한다.
	if (!IsValid(PawnOwner) || !PawnOwner->HasAuthority() || !IsValid(UpdatedComponent) || ShouldSkipUpdate(DeltaTime))
		return;
	if (!FMath::IsFinite(DeltaTime) || DeltaTime <= 0.0f)
		return;

	// 돌진이 끝나는 프레임에도 추적과 이격이 돌진 경로를 꺾지 않게 한다.
	if (IsCharging())
		MoveCharge(DeltaTime);
	else
		MoveTowardsPlayer(DeltaTime);

	// 충돌 이벤트에서 대상이 제거될 수 있으므로 각 스윕 뒤에 다시 확인한다.
	if (!IsValid(UpdatedComponent) || !IsValid(PawnOwner))
		return;
	ApplyGravity(DeltaTime);
	if (!IsValid(UpdatedComponent) || !IsValid(PawnOwner))
		return;

	UpdateComponentVelocity();
	if (UBBMonsterSpatialGridSubsystem* Grid = SpatialGrid.Get())
		Grid->UpdateMonsterCell(Cast<ABBBasicMonsterBase>(PawnOwner));
}

// 공격 시점의 목표 위치를 향해 수평 돌진을 시작한다.
bool UBBMonsterMovementComponent::StartCharge(const FVector& TargetLocation)
{
	// 이미 진행 중인 공격을 덮어쓰거나 이동할 수 없는 상태에서 피격을 판정하지 않는다.
	if (IsCharging() || !IsActive() || !IsComponentTickEnabled())
		return false;
	if (!IsValid(PawnOwner) || !PawnOwner->HasAuthority()) return false;
	if (!IsValid(UpdatedComponent) || TargetLocation.ContainsNaN())
		return false;
	if (!FMath::IsFinite(ChargeSpeed) || ChargeSpeed <= 0.0f)
		return false;
	if (!FMath::IsFinite(ChargeDistance) || ChargeDistance <= 0.0f)
		return false;

	// 수평 위치가 겹쳤으면 현재 전방으로 돌진하고, 이후에는 플레이어가 이동해도 방향을 유지한다.
	const FVector ToTarget = TargetLocation - UpdatedComponent->GetComponentLocation();
	const FVector Forward = UpdatedComponent->GetForwardVector().GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	ChargeDirection = ToTarget.GetSafeNormal2D(UE_SMALL_NUMBER, Forward);
	RemainingChargeDistance = ChargeDistance;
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
	// 돌진 도중 속도를 0으로 바꿔도 돌진 상태가 계속 남지 않도록 한다.
	const double Speed = GetMaxSpeed();
	const double StepDistance = FMath::Min(Speed * DeltaTime, RemainingChargeDistance);
	FHitResult Hit;
	if (StepDistance > 0.0)
		SafeMoveUpdatedComponent(ChargeDirection * StepDistance, ChargeDirection.ToOrientationQuat(), true, Hit);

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
	if (Hit.bBlockingHit && Hit.Normal.Z * StepZ < 0.0)
		Velocity.Z = 0.0;
}

// 플레이어 중심의 정지 구간을 유지하며 몬스터가 몰리면 정지 중에도 간격을 조정한다.
void UBBMonsterMovementComponent::MoveTowardsPlayer(float DeltaTime)
{
	// 목표가 사라지거나 수평 이동이 정지해도 이전 낙하 속도는 보존한다.
	Velocity.X = 0.0;
	Velocity.Y = 0.0;
	const double MaxStep = static_cast<double>(GetMaxSpeed()) * DeltaTime;
	if (MaxStep <= 0.0) return;

	const FVector StartLocation = UpdatedComponent->GetComponentLocation();
	const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	const bool bHasPlayer = IsValid(PlayerPawn) && PlayerPawn != PawnOwner;
	FVector Facing = UpdatedComponent->GetForwardVector().GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	FVector DesiredStep = FVector::ZeroVector;
	double MaxApproach = MaxStep;
	if (bHasPlayer)
	{
		// 수평 좌표가 일치하면 현재 바라보는 방향의 반대로 빠져나온다.
		const FVector ToPlayer = PlayerPawn->GetActorLocation() - StartLocation;
		Facing = ToPlayer.GetSafeNormal2D(UE_SMALL_NUMBER, Facing);
		const double TargetDistance = FMath::IsFinite(StopDistance) ? FMath::Max(StopDistance, 0.0f) : 0.0;
		const double Tolerance = FMath::IsFinite(StopDistanceTolerance) ? FMath::Clamp<double>(StopDistanceTolerance, 0.0, TargetDistance) : 0.0;
		const double DistanceError = ToPlayer.Size2D() - TargetDistance;

		// 허용 구간 밖에서만 추적 또는 후퇴하며 큰 프레임에서도 목표 거리를 지나치지 않는다.
		if (FMath::Abs(DistanceError) > Tolerance)
			DesiredStep = Facing * FMath::Clamp(DistanceError, -MaxStep, MaxStep);

		// 다른 몬스터에게 밀려도 플레이어와의 최소 거리를 우선한다.
		MaxApproach = FMath::Max(DistanceError + Tolerance, -MaxStep);
	}

	FVector Step = AdjustForNearbyMonsters(DesiredStep, MaxStep);
	const double Approach = FVector::DotProduct(Step, Facing);
	if (Approach > MaxApproach)
		Step -= Facing * (Approach - MaxApproach);

	Step = Step.GetClampedToMaxSize(MaxStep);
	if (Step.IsNearlyZero()) return;

	// 뒷걸음질하거나 옆으로 비킬 때도 플레이어를 바라보며 벽을 통과하지 않는다.
	FHitResult Hit;
	SafeMoveUpdatedComponent(Step, Facing.ToOrientationQuat(), true, Hit);
	if (!IsValid(UpdatedComponent) || Hit.bBlockingHit)
		return;

	const FVector ActualStep = UpdatedComponent->GetComponentLocation() - StartLocation;
	Velocity.X = ActualStep.X / DeltaTime;
	Velocity.Y = ActualStep.Y / DeltaTime;
}

// 주변 셀의 몬스터와 간격을 유지하도록 수평 이동량을 조정한다.
FVector UBBMonsterMovementComponent::AdjustForNearbyMonsters(const FVector& DesiredStep, double MaxStep)
{
	UBBMonsterSpatialGridSubsystem* Grid = SpatialGrid.Get();
	if (!Grid || !FMath::IsFinite(SeparationStrength) || SeparationStrength <= 0.0f)
		return DesiredStep;
	if (!FMath::IsFinite(SeparationDistance) || SeparationDistance <= 0.0f || !FMath::IsFinite(SearchRadius))
		return DesiredStep;

	// 한 프레임 이동 후 이격 거리 안으로 들어올 수 있는 이웃까지 조회한다.
	const float Spacing = FMath::Min(SeparationDistance, UBBMonsterSpatialGridSubsystem::MaxSearchRadius);
	const double RequiredRadius = FMath::Max<double>(SearchRadius, Spacing + MaxStep);
	const float QueryRadius = static_cast<float>(FMath::Min<double>(RequiredRadius, UBBMonsterSpatialGridSubsystem::MaxSearchRadius));
	const ABBBasicMonsterBase* Monster = Cast<ABBBasicMonsterBase>(PawnOwner);
	Grid->GetNearbyMonsters(Monster, QueryRadius, NearbyMonsters);
	const FVector Location = UpdatedComponent->GetComponentLocation();
	FVector Step = DesiredStep;
	FVector Separation = FVector::ZeroVector;
	for (const ABBBasicMonsterBase* OtherMonster : NearbyMonsters)
	{
		FVector Away = Location - OtherMonster->GetActorLocation();
		Away.Z = 0.0;
		const double Distance = Away.Size();
		if (Distance >= Spacing + MaxStep) continue;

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
