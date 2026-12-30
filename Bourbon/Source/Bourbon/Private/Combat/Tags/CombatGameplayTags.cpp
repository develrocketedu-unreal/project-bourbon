#include "Combat/Tags/CombatGameplayTags.h"

namespace CombatGameplayTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Dodge, "Input.Dodge", "Player input for dodge.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Dodge, "Ability.Dodge", "Identifies the dodge ability.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Dodging, "State.Dodging", "The character is currently dodging.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_PerfectDodgeWindow, "State.PerfectDodgeWindow", "The first hit on the dodging hero during this window triggers a perfect dodge.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Dodge_Perfect, "Event.Dodge.Perfect", "A perfect dodge avoided an incoming hit.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Parry, "Input.Parry", "Player input for parry.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Parry, "Ability.Parry", "Identifies the parry ability.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Parrying, "State.Parrying", "The character is currently parrying.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_ParryWindow, "State.ParryWindow", "The character can parry incoming attacks.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Event_Parry_Success, "Event.Parry.Success", "A parry blocked an incoming hit.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Block_Move, "Block.Move", "Blocks normal movement input.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Failure_InsufficientStamina, "Ability.Failure.InsufficientStamina", "The ability failed because the hero did not have enough stamina.");
}
