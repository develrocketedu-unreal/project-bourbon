#include "Utilities/CombatUtility.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Combat/Attributes/HeroAttributeSet.h"
#include "Combat/Tags/CombatGameplayTags.h"
#include "Data/DataAssets/Config/GameConfigDataAsset.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "MassEntitySubsystem.h"
#include "Utilities/GameInstanceUtility.h"
#include "Utilities/KzLog.h"

namespace
{
	bool IsWithinParryAngle(const AActor& Target, const FVector& TowardAttack, const float ParryAngle)
	{
		const FVector Forward = Target.GetActorForwardVector().GetSafeNormal2D();

		if (Forward.IsNearlyZero() || TowardAttack.IsNearlyZero())
		{
			return false;
		}

		const double HalfAngle = FMath::Min(ParryAngle, 360.0f) * 0.5;
		const double MinDot = FMath::Cos(FMath::DegreesToRadians(HalfAngle));

		return FVector::DotProduct(Forward, TowardAttack) >= MinDot - UE_DOUBLE_SMALL_NUMBER;
	}

	void SendHitEvent(UAbilitySystemComponent& AbilitySystem, const FGameplayTag EventTag, const FCombatHitContext& HitContext)
	{
		FGameplayEventData EventData;
		EventData.EventTag = EventTag;
		EventData.Instigator = HitContext.GetAttackerActor();
		EventData.Target = HitContext.GetTargetActor();
		EventData.EventMagnitude = HitContext.GetAttackPower();

		AbilitySystem.HandleGameplayEvent(EventTag, &EventData);
	}

	bool TryParry(UAbilitySystemComponent& AbilitySystem, const FCombatHitContext& HitContext)
	{
		if (!HitContext.CanParry() || !AbilitySystem.HasMatchingGameplayTag(CombatGameplayTags::State_ParryWindow))
		{
			return false;
		}

		const AActor* Target = HitContext.GetTargetActor();
		const UHeroAttributeSet* Attributes = AbilitySystem.GetSet<UHeroAttributeSet>();

		if (!Target || !Attributes)
		{
			KzLog::LogError(TEXT("Cannot resolve parry. Target or HeroAttributeSet is missing on %s."), *GetNameSafe(Target));

			return false;
		}

		const FVector TowardAttack = -HitContext.GetAttackDirection().GetSafeNormal2D();

		if (!IsWithinParryAngle(*Target, TowardAttack, Attributes->GetParryAngle()))
		{
			return false;
		}

		SendHitEvent(AbilitySystem, CombatGameplayTags::Event_Parry_Success, HitContext);

		return true;
	}
}

FCombatHitResult CombatUtility::ResolveHit(const UWorld* World, const FCombatHitContext& HitContext)
{
	if (!IsValidTarget(World, HitContext.GetTarget()))
	{
		return FCombatHitResult();
	}

	if (UAbilitySystemComponent* AbilitySystem = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(HitContext.GetTargetActor()))
	{
		if (AbilitySystem->HasMatchingGameplayTag(CombatGameplayTags::State_Dodging))
		{
			if (AbilitySystem->HasMatchingGameplayTag(CombatGameplayTags::State_PerfectDodgeWindow))
			{
				SendHitEvent(*AbilitySystem, CombatGameplayTags::Event_Dodge_Perfect, HitContext);

				return FCombatHitResult(ECombatHitType::PerfectDodge, 0.0f);
			}

			return FCombatHitResult(ECombatHitType::Dodge, 0.0f);
		}

		if (TryParry(*AbilitySystem, HitContext))
		{
			return FCombatHitResult(ECombatHitType::Parry, 0.0f);
		}
	}

	return FCombatHitResult(ECombatHitType::Hit, FMath::Max(0.0f, HitContext.GetAttackPower()));
}

void CombatUtility::ResolveKnockbackCollision(const FCombatUnit& KnockedBackUnit, const FCombatUnit& OtherUnit, const float Speed)
{
	AActor* KnockedBackActor = KnockedBackUnit.GetActor();
	AActor* OtherActor = OtherUnit.GetActor();

	if (!KnockedBackActor || !OtherActor || KnockedBackActor == OtherActor || Speed <= 0.0f)
	{
		return;
	}

	const UGameConfigDataAsset* GameConfig = GameInstanceUtility::GetGameConfigDataAsset(KnockedBackActor->GetWorld());
	if (!GameConfig || GameConfig->GetKnockbackDamagePerMeterPerSecond() <= 0.0f)
	{
		return;
	}

	const float Damage = Speed * 0.01f * GameConfig->GetKnockbackDamagePerMeterPerSecond();

	UGameplayStatics::ApplyDamage(OtherActor, Damage, nullptr, KnockedBackActor, nullptr);
	UGameplayStatics::ApplyDamage(KnockedBackActor, Damage, nullptr, OtherActor, nullptr);
}

bool CombatUtility::IsValidTarget(const UWorld* World, const FCombatUnit& Target)
{
	if (!World)
	{
		return false;
	}

	if (const AActor* Actor = Target.GetActor())
	{
		return Actor->GetWorld() == World;
	}

	const FMassEntityHandle EntityHandle = Target.GetEntityHandle();

	if (!EntityHandle.IsSet())
	{
		return false;
	}

	const UMassEntitySubsystem* MassSubsystem = World->GetSubsystem<UMassEntitySubsystem>();

	return MassSubsystem && MassSubsystem->GetEntityManager().IsEntityActive(EntityHandle);
}
