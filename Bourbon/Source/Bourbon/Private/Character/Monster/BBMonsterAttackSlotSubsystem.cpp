#include "Character/Monster/BBMonsterAttackSlotSubsystem.h"

#include "Character/Monster/BBBasicMonsterBase.h"
#include "GameFramework/PawnMovementComponent.h"

// 플레이어를 중심으로 한 원 위에 균등한 간격으로 자리 방향을 준비한다.
void UBBMonsterAttackSlotSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// 플레이어의 이동과 회전에 영향을 받지 않도록 월드 기준 수평 단위 방향만 저장한다.
	Slots.SetNum(FMath::Clamp(SlotCount, 1, 32));
	const double AngleStep = UE_DOUBLE_TWO_PI / Slots.Num();
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		FVector& Direction = Slots[Index].Direction;
		FMath::SinCos(&Direction.Y, &Direction.X, AngleStep * Index);
	}
}

// 살아 있고 이동을 갱신하는 몬스터만 자리를 점유할 수 있는지 확인한다.
bool UBBMonsterAttackSlotSubsystem::CanHoldSlot(const ABBBasicMonsterBase* Monster)
{
	if (!IsValid(Monster) || !Monster->IsAlive()) return false;

	// 이동이 비활성화된 몬스터가 자리를 계속 차지하지 않도록 한다.
	const UPawnMovementComponent* Movement = Monster->GetMovementComponent();
	if (!IsValid(Movement) || !Movement->IsActive() || !Movement->IsComponentTickEnabled())
		return false;

	return true;
}

// 기존 예약을 유지하거나 제외한 자리를 빼고 가장 가까운 빈자리를 예약한다.
bool UBBMonsterAttackSlotSubsystem::TryReserveSlot(ABBBasicMonsterBase* Monster, APawn* PlayerPawn, int32 ExcludedSlotIndex, int32& OutSlotIndex, FVector& OutSlotDirection)
{
	// 실패하면 호출자가 이전 예약 위치를 계속 사용하지 않도록 결과를 비운다.
	OutSlotIndex = INDEX_NONE;
	OutSlotDirection = FVector::ZeroVector;
	if (!CanHoldSlot(Monster) || !IsValid(PlayerPawn) || Monster == PlayerPawn)
		return false;
	if (Monster->GetWorld() != GetWorld() || PlayerPawn->GetWorld() != GetWorld())
		return false;

	// 플레이어가 새 Pawn으로 교체되면 이전 대상의 예약을 모두 반환한다.
	if (CurrentPlayer.Get() != PlayerPawn)
	{
		CurrentPlayer = PlayerPawn;
		for (FBBMonsterAttackSlot& Slot : Slots)
			Slot.Owner.Reset();
	}

	const FVector ToMonster = Monster->GetActorLocation() - PlayerPawn->GetActorLocation();
	double BestAlignment = -TNumericLimits<double>::Max();
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		FBBMonsterAttackSlot& Slot = Slots[Index];
		const ABBBasicMonsterBase* Occupant = Slot.Owner.Get();

		// 막힌 자리는 본인 예약만 해제하고 다른 몬스터의 예약은 그대로 둔다.
		if (Index == ExcludedSlotIndex)
		{
			if (Occupant == Monster)
				Slot.Owner.Reset();
			continue;
		}

		// 플레이어가 이동해도 이미 배정된 자리의 방향은 바꾸지 않는다.
		if (Occupant == Monster)
		{
			OutSlotIndex = Index;
			break;
		}
		if (CanHoldSlot(Occupant))
			continue;

		// 같은 반경의 자리 중 현재 위치와 내적이 가장 큰 방향이 가장 가깝다.
		const double Alignment = FVector::DotProduct(ToMonster, Slot.Direction);
		if (Alignment > BestAlignment)
		{
			BestAlignment = Alignment;
			OutSlotIndex = Index;
		}
	}

	if (OutSlotIndex == INDEX_NONE) return false;

	Slots[OutSlotIndex].Owner = Monster;
	OutSlotDirection = Slots[OutSlotIndex].Direction;
	return true;
}

// 요청한 몬스터가 소유한 자리만 반환한다.
void UBBMonsterAttackSlotSubsystem::ReleaseSlot(const ABBBasicMonsterBase* Monster)
{
	if (!Monster) return;

	// 같은 자리가 다른 몬스터에게 재배정된 뒤에 도착한 반환 요청은 무시한다.
	for (FBBMonsterAttackSlot& Slot : Slots)
	{
		if (Slot.Owner.Get() != Monster)
			continue;

		Slot.Owner.Reset();
		break;
	}
}
