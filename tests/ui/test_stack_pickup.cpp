#include "doctest.h"

#include "GameLogic/Items/StackPickupNotice.h"

TEST_CASE("a pickup into a stack is announced by the stack's next growth, once")
{
    GameLogic::Items::StackPickupNotice notice;
    CHECK_FALSE(notice.Take(1, 2)); // nothing was picked up

    notice.Expect();
    CHECK_FALSE(notice.Take(50, 49)); // a potion used meanwhile
    CHECK(notice.Take(1, 2));
    CHECK_FALSE(notice.Take(2, 3));
}
