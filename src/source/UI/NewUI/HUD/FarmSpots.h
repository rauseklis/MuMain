// Where the server's monster farm spots are, shown as markers on the TAB map.
#pragma once

#include <span>

namespace UI::MiniMap::FarmSpots
{
struct Spot
{
    int Map;
    int X;
    int Y;
    const wchar_t* Label;
};

// The spots of one map; empty for a map without any.
std::span<const Spot> OfMap(int map);
} // namespace UI::MiniMap::FarmSpots
