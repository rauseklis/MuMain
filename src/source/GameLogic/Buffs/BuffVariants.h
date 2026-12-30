#pragma once

#include <vector>

#include "Core/Globals/_enum.h"

// Many buffs exist in a plain and in stronger master versions, each with its own effect number.
namespace GameLogic::Buffs
{
// The plain effect a master version belongs to; any other effect is returned unchanged.
eBuffState PlainVariant(eBuffState buff);

// The buffs with only the strongest version of each, in the order they came. Values which are no buff are dropped.
std::vector<eBuffState> KeepStrongest(const std::vector<eBuffState>& buffs);
} // namespace GameLogic::Buffs
