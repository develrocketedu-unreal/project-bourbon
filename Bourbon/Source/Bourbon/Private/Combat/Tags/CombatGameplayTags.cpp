#include "Combat/Tags/CombatGameplayTags.h"

namespace CombatGameplayTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Input_Dodge, "Input.Dodge", "Player input for dodge.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Dodge, "Ability.Dodge", "Identifies the dodge ability.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Dodging, "State.Dodging", "The character is currently dodging.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Block_Move, "Block.Move", "Blocks normal movement input.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(GameplayCue_Dodge, "GameplayCue.Dodge", "Visual and audio effects for dodge.");
}
