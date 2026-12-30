#include "stdafx.h"
#include "doctest.h"

#include "GameLogic/Buffs/BuffVariants.h"

using GameLogic::Buffs::KeepStrongest;
using Buffs = std::vector<eBuffState>;

TEST_CASE("different buffs are all kept, in their order")
{
    const Buffs active = {eBuff_Attack, eBuff_Defense, eBuff_WizDefense};
    CHECK(KeepStrongest(active) == active);
}

TEST_CASE("a stronger version replaces the weaker one of the same buff")
{
    CHECK(KeepStrongest({eBuff_Life, EFFECT_GREATER_LIFE_MASTERED, EFFECT_GREATER_LIFE_ENHANCED})
          == Buffs{EFFECT_GREATER_LIFE_MASTERED});
}

TEST_CASE("no buff and unknown values are dropped")
{
    CHECK(KeepStrongest({eBuffNone, eBuff_Count, eBuff_Attack}) == Buffs{eBuff_Attack});
}
