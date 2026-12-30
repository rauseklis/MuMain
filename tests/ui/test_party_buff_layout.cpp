#include "doctest.h"

#include "UI/NewUI/Party/PartyBuffLayout.h"

namespace Layout = UI::Party::Buffs::Layout;

TEST_CASE("at most five icons are shown")
{
    CHECK(Layout::IconCount(0) == 0);
    CHECK(Layout::IconCount(3) == 3);
    CHECK(Layout::IconCount(9) == 5);
}

TEST_CASE("icons sit left of the row, right-aligned and not overlapping")
{
    constexpr int rowLeft = 561;
    constexpr int count = 3;
    for (int index = 0; index + 1 < count; ++index)
    {
        CHECK(Layout::IconX(rowLeft, index, count) + Layout::IconWidth < Layout::IconX(rowLeft, index + 1, count));
    }
    CHECK(Layout::IconX(rowLeft, count - 1, count) + Layout::IconWidth < rowLeft);
}
