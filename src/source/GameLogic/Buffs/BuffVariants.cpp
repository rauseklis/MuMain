#include "stdafx.h"

#include "GameLogic/Buffs/BuffVariants.h"

#include <array>

namespace GameLogic::Buffs
{
namespace
{
int Tier(eBuffState buf)
{
    switch (buf)
    {
    case EFFECT_GREATER_LIFE_ENHANCED:
    case EFFECT_MAGIC_CIRCLE_IMPROVED:
    case EFFECT_GREATER_CRITICAL_DAMAGE_EXTENDED:
    case EFFECT_INFINITY_ARROW_IMPROVED:
    case EFFECT_BLIND_IMPROVED:
    case EFFECT_POISON_ARROW_IMPROVED:
    case EFFECT_BLESS_IMPROVED:
    case EFFECT_IRON_DEFENSE_IMPROVED:
    case EFFECT_BLOOD_HOWLING_IMPROVED:
    case EFFECT_GREATER_DEFENSE_SUCCESS_RATE_IMPROVED:
    case EFFECT_FITNESS_IMPROVED:
    case EFFECT_MANA_SHIELD_MASTERED:
        return 1;
    case EFFECT_GREATER_LIFE_MASTERED:
    case EFFECT_MAGIC_CIRCLE_ENHANCED:
    case EFFECT_GREATER_CRITICAL_DAMAGE_MASTERED:
    case EFFECT_GREATER_DEFENSE_SUCCESS_RATE_ENHANCED:
        return 2;
    default:
        return 0;
    }
}

bool IsBuff(eBuffState buff)
{
    return buff != eBuffNone && buff < eBuff_Count;
}
} // namespace

eBuffState PlainVariant(eBuffState raw)
{
    switch (raw)
    {
    case EFFECT_GREATER_LIFE_ENHANCED:
    case EFFECT_GREATER_LIFE_MASTERED:
        return eBuff_Life;
    case EFFECT_MAGIC_CIRCLE_IMPROVED:
    case EFFECT_MAGIC_CIRCLE_ENHANCED:
        return eBuff_SwellOfMagicPower;
    case EFFECT_GREATER_CRITICAL_DAMAGE_MASTERED:
    case EFFECT_GREATER_CRITICAL_DAMAGE_EXTENDED:
        return eBuff_AddCriticalDamage;
    case EFFECT_INFINITY_ARROW_IMPROVED:
        return eBuff_InfinityArrow;
    case EFFECT_BLIND_IMPROVED:
        return eDeBuff_Blind;
    case EFFECT_POISON_ARROW_IMPROVED:
        return EFFECT_POISON_ARROW;
    case EFFECT_BLESS_IMPROVED:
        return EFFECT_BLESS;
    case EFFECT_IRON_DEFENSE_IMPROVED:
        return EFFECT_IRON_DEFENSE;
    case EFFECT_BLOOD_HOWLING_IMPROVED:
        return EFFECT_BLOOD_HOWLING;
    case EFFECT_GREATER_DEFENSE_SUCCESS_RATE_IMPROVED:
    case EFFECT_GREATER_DEFENSE_SUCCESS_RATE_ENHANCED:
        return eBuff_Def_up_Ourforces;
    case EFFECT_FITNESS_IMPROVED:
        return eBuff_Hp_up_Ourforces;
    case EFFECT_MANA_SHIELD_MASTERED:
        return eBuff_WizDefense;
    default:
        return raw;
    }
}

std::vector<eBuffState> KeepStrongest(const std::vector<eBuffState>& buffs)
{
    std::array<eBuffState, eBuff_Count> strongest{};
    for (const eBuffState buff : buffs)
    {
        if (!IsBuff(buff))
        {
            continue;
        }
        eBuffState& best = strongest[PlainVariant(buff)];
        if (best == eBuffNone || Tier(buff) > Tier(best))
        {
            best = buff;
        }
    }

    std::vector<eBuffState> kept;
    for (const eBuffState buff : buffs)
    {
        if (IsBuff(buff) && strongest[PlainVariant(buff)] == buff)
        {
            kept.push_back(buff);
        }
    }
    return kept;
}
} // namespace GameLogic::Buffs
