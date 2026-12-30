#include "BBMassEntity/Data/Fragments/BBMassMonsterCollisionFragment.h"

// 공격 경로와 캡슐 중심선 사이의 최단 거리로 근접, 범위, 투사체의 교차 여부를 구한다.
bool FBBMassMonsterCollisionFragment::IntersectsSweep(const FTransform& Transform, const FVector& Start, const FVector& End, double SweepRadius) const
{
	if (Radius <= 0.0f || HalfHeight < Radius) return false;
	if (!FMath::IsFinite(SweepRadius) || SweepRadius < 0.0) return false;

	// 반구 두 개를 제외한 길이에 축 방향의 배율을 적용한다.
	const FVector Scale = Transform.GetScale3D().GetAbs();
	const double ScaledRadius = Radius * FMath::Min(Scale.X, Scale.Y);
	const double ScaledHalfHeight = HalfHeight * Scale.Z;
	if (ScaledRadius <= 0.0 || ScaledHalfHeight <= 0.0) return false;
	const FVector Axis = Transform.GetUnitAxis(EAxis::Z) * FMath::Max(0.0, ScaledHalfHeight - ScaledRadius);
	const FVector Center = Transform.GetLocation();
	FVector OnAttack;
	FVector OnCapsule;
	// 시작점과 끝점이 같은 구형 범위 공격이나 높이가 짧은 구형 몬스터도 처리한다.
	FMath::SegmentDistToSegmentSafe(Start, End, Center - Axis, Center + Axis, OnAttack, OnCapsule);
	return FVector::DistSquared(OnAttack, OnCapsule) <= FMath::Square(ScaledRadius + SweepRadius);
}
