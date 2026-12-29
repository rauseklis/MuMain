#include "stdafx.h"
#include "GameLogic/Skills/WeaponRequirement.h"

#include "Engine/Object/ZzzInfomation.h"
#include "GameLogic/Skills/SkillManager.h"

namespace GameLogic::Skills
{
namespace
{
bool NeedsWeapon(ActionSkillType baseSkill)
{
    switch (baseSkill)
    {
    case AT_SKILL_TWISTING_SLASH:
    case AT_SKILL_RAGEFUL_BLOW:
    case AT_SKILL_DEATHSTAB:
    case AT_SKILL_IMPALE:
    case AT_SKILL_FIRE_SLASH:
    case AT_SKILL_POWER_SLASH:
    case AT_SKILL_SPIRAL_SLASH:
    case AT_SKILL_FORCE:
    case AT_SKILL_FIREBURST:
    case AT_SKILL_THUNDER_STRIKE:
    case AT_SKILL_FORCE_WAVE:
    case AT_SKILL_FIRE_SCREAM:
    case AT_SKILL_STRIKE_OF_DESTRUCTION:
    case AT_SKILL_FLAME_STRIKE:
    case AT_SKILL_CHAOTIC_DISEIER:
    case AT_SKILL_KILLING_BLOW:
    case AT_SKILL_BEAST_UPPERCUT:
    case AT_SKILL_CHAIN_DRIVE:
    case AT_SKILL_DARKSIDE:
    case AT_SKILL_DRAGON_ROAR:
    case AT_SKILL_DRAGON_KICK:
    case AT_SKILL_OCCUPY:
    case AT_SKILL_PHOENIX_SHOT:
        return true;
    default:
        return false;
    }
}

// A weapon is anything from the sword to the staff groups, except arrows and bolts. Shields don't count.
bool IsWeapon(int itemType)
{
    return itemType >= ITEM_SWORD && itemType < ITEM_SHIELD && itemType != ITEM_BOLT && itemType != ITEM_ARROWS;
}
} // namespace

bool LacksWeaponFor(ActionSkillType skill)
{
    if (!NeedsWeapon(gSkillManager.MasterSkillToBaseSkillIndex(skill)))
    {
        return false;
    }

    const bool rightHand = IsWeapon(CharacterMachine->Equipment[EQUIPMENT_WEAPON_RIGHT].Type);
    const bool leftHand = IsWeapon(CharacterMachine->Equipment[EQUIPMENT_WEAPON_LEFT].Type);
    return !rightHand && !leftHand;
}
} // namespace GameLogic::Skills
