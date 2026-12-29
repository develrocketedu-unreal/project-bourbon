#include "Utilities/CombatUtility.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Combat/Tags/CombatGameplayTags.h"
#include "Engine/World.h"
#include "MassEntitySubsystem.h"

namespace
{
	void SendHitEvent(UAbilitySystemComponent& AbilitySystem, const FGameplayTag EventTag, const FCombatHitContext& HitContext)
	{
		FGameplayEventData EventData;
		EventData.EventTag = EventTag;
		EventData.Instigator = HitContext.GetAttackerActor();
		EventData.Target = HitContext.GetTargetActor();
		EventData.EventMagnitude = HitContext.GetAttackPower();

		AbilitySystem.HandleGameplayEvent(EventTag, &EventData);
	}
}

FCombatHitResult CombatUtility::ResolveHit(const UWorld* World, const FCombatHitContext& HitContext)
{
	if (!IsValidTarget(World, HitContext.GetTarget()))
	{
		return FCombatHitResult();
	}

	if (UAbilitySystemComponent* AbilitySystem = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(HitContext.GetTarget().GetActor()))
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

		if (HitContext.CanParry() && AbilitySystem->HasMatchingGameplayTag(CombatGameplayTags::State_ParryWindow))
		{
			SendHitEvent(*AbilitySystem, CombatGameplayTags::Event_Parry_Success, HitContext);

			return FCombatHitResult(ECombatHitType::Parry, 0.0f);
		}
	}

	return FCombatHitResult(ECombatHitType::Hit, FMath::Max(0.0f, HitContext.GetAttackPower()));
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
