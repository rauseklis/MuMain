#include "doctest.h"

#include "GameLogic/Quests/QuestItems.h"

namespace Items = GameLogic::Quests::Items;

TEST_CASE("only the items of the gather quests are story items")
{
    CHECK_FALSE(Items::IsStoryItem(Items::ItemType(14, 199)));
    CHECK(Items::IsStoryItem(Items::ItemType(14, 200)));
    CHECK(Items::IsStoryItem(Items::ItemType(14, 359)));
    CHECK_FALSE(Items::IsStoryItem(Items::ItemType(14, 360)));
    CHECK_FALSE(Items::IsStoryItem(Items::ItemType(13, 200)));
}

TEST_CASE("the count on a quest item shows how many are still asked for")
{
    CHECK(Items::CountLabel(1, 3) == L"1/3");
    CHECK(Items::CountLabel(3, 3) == L"3/3");
    CHECK(Items::CountLabel(0, 3) == L"1/3"); // a single item has no count of its own
    CHECK(Items::CountLabel(2, 0) == L"2");   // no running quest asks for it
}

TEST_CASE("the Honour Points message is read, and a short one is ignored")
{
    const std::uint8_t message[] = {0xC1, 0x08, 0xF6, 0x31, 0x2C, 0x01, 0x00, 0x00};
    CHECK(Items::ReadHonorPoints(message, 8) == 300u);
    CHECK(Items::ReadHonorPoints(message, 7) == 0u);
}

TEST_CASE("the goals message names the item and the asked amount")
{
    const std::uint8_t message[] = {0xC1, 0x0D, 0xF6, 0x32, 0x02, 14, 200, 0, 3, 14, 201, 0, 4};
    const auto goals = Items::ReadGoals(message, 13);
    REQUIRE(goals.size() == 2);
    CHECK(goals.at(Items::ItemType(14, 200)) == 3);
    CHECK(goals.at(Items::ItemType(14, 201)) == 4);
    CHECK(Items::ReadGoals(message, 12).size() == 1); // a cut entry is left out
    CHECK(Items::ReadGoals(message, 4).empty());
}
