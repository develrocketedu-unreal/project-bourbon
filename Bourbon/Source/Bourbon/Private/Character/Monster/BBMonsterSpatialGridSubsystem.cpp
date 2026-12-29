#include "Character/Monster/BBMonsterSpatialGridSubsystem.h"

#include "Character/Monster/BBBasicMonsterBase.h"

// 월드가 유지되는 동안 사용할 셀 크기를 확정한다.
void UBBMonsterSpatialGridSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// 설정을 다시 읽더라도 이미 등록된 셀과 새로 계산하는 셀의 기준을 일치시킨다.
	if (FMath::IsFinite(CellSize))
		ActiveCellSize = FMath::Max(CellSize, 40.0f);
}

// 월드 좌표를 해당 위치가 속한 셀 좌표로 변환한다.
FInt64Point UBBMonsterSpatialGridSubsystem::GetCell(const FVector& Location) const
{
	// 음수 좌표도 원점을 경계로 같은 크기의 셀에 속하도록 내림한다.
	return FInt64Point(FMath::FloorToInt64(Location.X / ActiveCellSize), FMath::FloorToInt64(Location.Y / ActiveCellSize));
}

// 몬스터를 현재 위치의 셀에 한 번만 등록한다.
void UBBMonsterSpatialGridSubsystem::RegisterMonster(ABBBasicMonsterBase* Monster)
{
	// 중복 등록과 이동 후 재등록도 동일한 경계 검사로 처리한다.
	UpdateMonsterCell(Monster);
}

// 몬스터를 격자에서 제거하고 비어 있는 셀을 정리한다.
void UBBMonsterSpatialGridSubsystem::UnregisterMonster(ABBBasicMonsterBase* Monster)
{
	// 제거 중인 개체도 마지막으로 등록된 셀에서 찾을 수 있도록 객체 키로 조회한다.
	const TObjectKey<ABBBasicMonsterBase> MonsterKey(Monster);
	FInt64Point PreviousCell;
	if (!CellByMonster.RemoveAndCopyValue(MonsterKey, PreviousCell))
		return;

	// 셀 내 순서를 유지할 필요가 없으므로 마지막 원소와 교환해 제거한다.
	auto& Occupants = MonstersByCell.FindChecked(PreviousCell);
	Occupants.RemoveSingleSwap(MonsterKey, EAllowShrinking::No);
	if (Occupants.IsEmpty())
		MonstersByCell.Remove(PreviousCell);
}

// 몬스터가 셀 경계를 넘었을 때만 소속을 옮긴다.
void UBBMonsterSpatialGridSubsystem::UpdateMonsterCell(ABBBasicMonsterBase* Monster)
{
	if (!IsValid(Monster) || Monster->GetWorld() != GetWorld())
		return;

	// 이동량이 작아 셀이 유지되는 동안에는 두 컨테이너 모두 변경하지 않는다.
	const TObjectKey<ABBBasicMonsterBase> MonsterKey(Monster);
	const FInt64Point CurrentCell = GetCell(Monster->GetActorLocation());
	if (const FInt64Point* PreviousCell = CellByMonster.Find(MonsterKey))
	{
		if (*PreviousCell == CurrentCell) return;
		UnregisterMonster(Monster);
	}

	// 새 셀에만 등록해 한 개체가 여러 번 검색되지 않도록 한다.
	MonstersByCell.FindOrAdd(CurrentCell).Add(MonsterKey);
	CellByMonster.Add(MonsterKey, CurrentCell);
}

// 수평 탐색 반경 안에 있는 다른 몬스터로 결과 배열을 채운다.
void UBBMonsterSpatialGridSubsystem::GetNearbyMonsters(const ABBBasicMonsterBase* Monster, float SearchRadius, TArray<ABBBasicMonsterBase*>& OutMonsters) const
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
