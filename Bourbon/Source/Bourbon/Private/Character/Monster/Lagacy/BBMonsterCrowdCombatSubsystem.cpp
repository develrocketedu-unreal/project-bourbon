#include "Character/Monster/Lagacy/BBMonsterCrowdCombatSubsystem.h"

#include "Character/Monster/Lagacy/BBBasicMonsterBase.h"
#include "Engine/World.h"
#include "GameFramework/PawnMovementComponent.h"

// 월드에서 사용할 셀 크기와 플레이어 주위의 공격 자리 방향을 확정한다.
void UBBMonsterCrowdCombatSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// 설정을 다시 읽더라도 이미 등록된 셀과 새로 계산하는 셀의 기준을 일치시킨다.
	if (FMath::IsFinite(CellSize))
		ActiveCellSize = FMath::Max(CellSize, 40.0f);

	// 플레이어의 이동과 회전에 영향을 받지 않도록 월드 기준 수평 단위 방향만 저장한다.
	Slots.SetNum(FMath::Clamp(SlotCount, 1, 32));
	const double AngleStep = UE_DOUBLE_TWO_PI / Slots.Num();
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		FVector& Direction = Slots[Index].Direction;
		FMath::SinCos(&Direction.Y, &Direction.X, AngleStep * Index);
	}
}

// 월드 좌표를 해당 위치가 속한 셀 좌표로 변환한다.
FInt64Point UBBMonsterCrowdCombatSubsystem::GetCell(const FVector& Location) const
{
	// 음수 좌표도 원점을 경계로 같은 크기의 셀에 속하도록 내림한다.
	return FInt64Point(FMath::FloorToInt64(Location.X / ActiveCellSize), FMath::FloorToInt64(Location.Y / ActiveCellSize));
}

// 몬스터를 현재 위치의 셀에 한 번만 등록한다.
void UBBMonsterCrowdCombatSubsystem::RegisterMonster(ABBBasicMonsterBase* Monster)
{
	// 중복 등록과 이동 후 재등록도 동일한 경계 검사로 처리한다.
	UpdateMonsterCell(Monster);
}

// 월드를 떠나는 몬스터의 공격 자리를 반환하고 격자에서 제거한다.
void UBBMonsterCrowdCombatSubsystem::UnregisterMonster(ABBBasicMonsterBase* Monster)
{
	if (!Monster) return;

	// 격자 등록 여부와 관계없이 이 몬스터의 예약을 먼저 정리한다.
	ReleaseSlot(Monster);

	// 제거 중인 개체도 마지막으로 등록된 셀에서 찾을 수 있도록 객체 키로 조회한다.
	const TObjectKey<ABBBasicMonsterBase> MonsterKey(Monster);
	FInt64Point PreviousCell;
	if (CellByMonster.RemoveAndCopyValue(MonsterKey, PreviousCell))
		RemoveMonsterFromCell(MonsterKey, PreviousCell);
}

// 공격 자리와 무관하게 이전 셀의 목록에서 몬스터를 제거한다.
void UBBMonsterCrowdCombatSubsystem::RemoveMonsterFromCell(const TObjectKey<ABBBasicMonsterBase>& MonsterKey, const FInt64Point& PreviousCell)
{
	// 셀 내 순서를 유지할 필요가 없으므로 마지막 원소와 교환해 제거한다.
	auto& Occupants = MonstersByCell.FindChecked(PreviousCell);
	Occupants.RemoveSingleSwap(MonsterKey, EAllowShrinking::No);
	if (Occupants.IsEmpty())
		MonstersByCell.Remove(PreviousCell);
}

// 몬스터가 셀 경계를 넘었을 때만 예약을 유지한 채 소속을 옮긴다.
void UBBMonsterCrowdCombatSubsystem::UpdateMonsterCell(ABBBasicMonsterBase* Monster)
{
	if (!IsValid(Monster) || Monster->GetWorld() != GetWorld())
		return;

	// 이동량이 작아 셀이 유지되는 동안에는 두 컨테이너 모두 변경하지 않는다.
	const TObjectKey<ABBBasicMonsterBase> MonsterKey(Monster);
	const FInt64Point CurrentCell = GetCell(Monster->GetActorLocation());
	if (FInt64Point* PreviousCell = CellByMonster.Find(MonsterKey))
	{
		if (*PreviousCell == CurrentCell) return;

		// 셀 이동은 월드 이탈과 구분해 공격 자리를 유지하고 기존 등록 좌표만 바꾼다.
		RemoveMonsterFromCell(MonsterKey, *PreviousCell);
		*PreviousCell = CurrentCell;
	}
	else
		CellByMonster.Add(MonsterKey, CurrentCell);

	// 새 셀에만 등록해 한 개체가 여러 번 검색되지 않도록 한다.
	MonstersByCell.FindOrAdd(CurrentCell).Add(MonsterKey);
}

// 수평 탐색 반경 안에 있는 다른 몬스터로 결과 배열을 채운다.
void UBBMonsterCrowdCombatSubsystem::GetNearbyMonsters(const ABBBasicMonsterBase* Monster, float SearchRadius, TArray<ABBBasicMonsterBase*>& OutMonsters) const
{
	// 호출자가 매 프레임 재사용하는 배열에 이전 검색 결과가 남지 않도록 한다.
	OutMonsters.Reset();
	if (!IsValid(Monster) || Monster->GetWorld() != GetWorld())
		return;
	if (!FMath::IsFinite(SearchRadius) || SearchRadius <= 0.0f)
		return;

	// 반경이 셀보다 크거나 탐색 중심이 경계에 가까운 경우에도 필요한 셀을 모두 포함한다.
	const double Radius = FMath::Min(SearchRadius, MaxSearchRadius);
	const double RadiusSquared = FMath::Square(Radius);
	const FVector Center = Monster->GetActorLocation();
	const FVector Extent(Radius, Radius, 0.0);
	const FInt64Point MinCell = GetCell(Center - Extent);
	const FInt64Point MaxCell = GetCell(Center + Extent);

	for (int64 Y = MinCell.Y; Y <= MaxCell.Y; ++Y)
	{
		// 탐색 원과 만나지 않는 모서리 셀은 격자 조회 전에 건너뛴다.
		const double Bottom = static_cast<double>(Y) * ActiveCellSize;
		const double NearestY = FMath::Clamp(Center.Y, Bottom, Bottom + ActiveCellSize);
		const double DistanceSquaredY = FMath::Square(Center.Y - NearestY);
		for (int64 X = MinCell.X; X <= MaxCell.X; ++X)
		{
			const double Left = static_cast<double>(X) * ActiveCellSize;
			const double NearestX = FMath::Clamp(Center.X, Left, Left + ActiveCellSize);
			if (FMath::Square(Center.X - NearestX) + DistanceSquaredY > RadiusSquared)
				continue;

			const auto* Occupants = MonstersByCell.Find(FInt64Point(X, Y));
			if (!Occupants)
				continue;

			// 파괴된 개체와 자기 자신을 제외하고 원형 범위 안에 있는 개체만 반환한다.
			for (const TObjectKey<ABBBasicMonsterBase>& CandidateKey : *Occupants)
			{
				ABBBasicMonsterBase* Candidate = CandidateKey.ResolveObjectPtr();
				if (!Candidate || Candidate == Monster)
					continue;
				if (FVector::DistSquared2D(Center, Candidate->GetActorLocation()) <= RadiusSquared)
					OutMonsters.Add(Candidate);
			}
		}
	}
}

// 살아 있고 이동을 갱신하는 몬스터만 자리를 점유할 수 있는지 확인한다.
bool UBBMonsterCrowdCombatSubsystem::CanHoldSlot(const ABBBasicMonsterBase* Monster)
{
	if (!IsValid(Monster) || !Monster->IsAlive()) return false;

	// 이동이 비활성화된 몬스터가 자리를 계속 차지하지 않도록 한다.
	const UPawnMovementComponent* Movement = Monster->GetMovementComponent();
	if (!IsValid(Movement) || !Movement->IsActive() || !Movement->IsComponentTickEnabled())
		return false;

	return true;
}

// 기존 예약을 유지하거나 제외한 자리를 빼고 가장 가까운 빈자리를 예약한다.
bool UBBMonsterCrowdCombatSubsystem::TryReserveSlot(ABBBasicMonsterBase* Monster, APawn* PlayerPawn, int32 ExcludedSlotIndex, int32& OutSlotIndex, FVector& OutSlotDirection)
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
void UBBMonsterCrowdCombatSubsystem::ReleaseSlot(const ABBBasicMonsterBase* Monster)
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
