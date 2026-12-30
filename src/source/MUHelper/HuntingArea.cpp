#include "HuntingArea.h"

#include <cmath>
#include <cstdlib>

namespace MUHelper::HuntingArea
{

int Distance(Tile from, Tile to)
{
    const int dx = from.x - to.x;
    const int dy = from.y - to.y;
    return static_cast<int>(std::ceil(std::sqrt(static_cast<double>(dx * dx + dy * dy))));
}

bool Contains(Tile start, int huntingRange, Tile monster)
{
    const int dx = std::abs(monster.x - start.x);
    const int dy = std::abs(monster.y - start.y);
    return dx <= huntingRange && dy <= huntingRange;
}
} // namespace MUHelper::HuntingArea
