#pragma once

#include "Core/Globals/_enum.h" // ActionSkillType

// The attack skills of Dark Knight, Magic Gladiator, Dark Lord and Rage Fighter which need a weapon in hand.
// Buffs are not in the list. The server has the same list (WeaponSkillRule) and refuses these casts too.
namespace GameLogic::Skills
{
// True when the skill needs a weapon and the hero holds none.
[[nodiscard]] bool LacksWeaponFor(ActionSkillType skill);
} // namespace GameLogic::Skills
