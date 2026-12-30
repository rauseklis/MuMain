#pragma once

#include <algorithm>
#include <cstddef>

// Where a party member's buff icons go: in a line left of the member's row, ending next to it.
namespace UI::Party::Buffs::Layout
{
// The artwork is 20 x 28; a row of the party list is 23 high.
constexpr int IconWidth = 12;
constexpr int IconHeight = 17;
constexpr int IconGap = 1;
constexpr int IconTopInset = 2;
constexpr int MaxIcons = 5;

constexpr int IconCount(std::size_t buffCount)
{
    return static_cast<int>(std::min(buffCount, static_cast<std::size_t>(MaxIcons)));
}

constexpr int IconX(int rowLeft, int index, int count)
{
    return rowLeft - (count - index) * (IconWidth + IconGap);
}
} // namespace UI::Party::Buffs::Layout
