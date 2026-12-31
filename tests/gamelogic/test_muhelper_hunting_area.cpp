#include "doctest.h"

#include "MUHelper/HuntingArea.h"

namespace Area = MUHelper::HuntingArea;
using Area::Tile;

TEST_CASE("distance is the straight line in tiles, rounded up")
{
    CHECK(Area::Distance({0, 0}, {3, 4}) == 5);
    CHECK(Area::Distance({10, 10}, {10, 10}) == 0);
    CHECK(Area::Distance({0, 0}, {6, 6}) == 9);
}

TEST_CASE("the hunting area is measured from where the helper was started")
{
    const Tile start{100, 100};

    CHECK(Area::Contains(start, 2, {102, 100}));
    CHECK_FALSE(Area::Contains(start, 2, {103, 100}));
    // A monster 20 tiles from the start is outside, wherever the character stands now.
    CHECK_FALSE(Area::Contains(start, 2, {120, 100}));
}

TEST_CASE("range 1 is one tile in every direction")
{
    const Tile start{100, 100};

    for (int dx = -2; dx <= 2; ++dx)
    {
        for (int dy = -2; dy <= 2; ++dy)
        {
            CAPTURE(dx);
            CAPTURE(dy);
            const bool neighbour = dx >= -1 && dx <= 1 && dy >= -1 && dy <= 1;
            CHECK(Area::Contains(start, 1, {start.x + dx, start.y + dy}) == neighbour);
        }
    }
}
