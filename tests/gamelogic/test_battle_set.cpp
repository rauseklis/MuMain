#include "doctest.h"

#include "GameLogic/Items/BattleSet.h"

namespace Battle = GameLogic::Items::BattleSet;

namespace
{
constexpr int ItemsPerGroup = 512;

constexpr int Item(int group, int number)
{
    return group * ItemsPerGroup + number;
}
} // namespace

TEST_CASE("numbers 90 to 96 in groups 7 to 11 are Battle pieces")
{
    CHECK(Battle::IsBattlePiece(Item(7, 90), ItemsPerGroup));
    CHECK(Battle::IsBattlePiece(Item(11, 96), ItemsPerGroup));
    CHECK_FALSE(Battle::IsBattlePiece(Item(6, 90), ItemsPerGroup));
    CHECK_FALSE(Battle::IsBattlePiece(Item(8, 89), ItemsPerGroup));
    CHECK_FALSE(Battle::IsBattlePiece(Item(8, 97), ItemsPerGroup));
    CHECK_FALSE(Battle::IsBattlePiece(-1, ItemsPerGroup));
}

TEST_CASE("a Battle piece maps to its original, other items stay")
{
    CHECK(Battle::GetOriginalType(Item(8, 90), ItemsPerGroup) == Item(8, 1));
    CHECK(Battle::GetOriginalType(Item(7, 95), ItemsPerGroup) == Item(7, 59));
    CHECK(Battle::GetOriginalType(Item(9, 96), ItemsPerGroup) == Item(9, 15));
    CHECK(Battle::GetOriginalType(Item(8, 40), ItemsPerGroup) == Item(8, 40));
    CHECK(Battle::GetOriginalType(-1, ItemsPerGroup) == -1);
}

TEST_CASE("Sacred and Storm Crow have four pieces")
{
    CHECK(Battle::GetPieceCount(Item(8, 90), ItemsPerGroup) == 5);
    CHECK(Battle::GetPieceCount(Item(8, 95), ItemsPerGroup) == 4);
    CHECK(Battle::GetPieceCount(Item(8, 96), ItemsPerGroup) == 4);
}
