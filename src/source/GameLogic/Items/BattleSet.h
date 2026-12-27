#pragma once

// The seven Battle armor sets: copies of seven existing sets with item numbers 90 to 96 (groups 7 to 11), bound
// to their owner. Sacred (95) has no gloves and Storm Crow (96) no helmet. The server applies the full set
// options; the client draws the pieces like their originals, with an emerald aura for the complete set.
namespace GameLogic::Items::BattleSet
{
inline constexpr int FirstNumber = 90;
inline constexpr int FirstGroup = 7; // Helm
inline constexpr int LastGroup = 11; // Boots

// The item number of the original set, in the order of the Battle numbers 90 to 96.
inline constexpr int OriginalNumbers[] = {1, 3, 14, 40, 25, 59, 15};
inline constexpr int LastNumber = FirstNumber + 6;
inline constexpr int SacredNumber = 95;
inline constexpr int StormCrowNumber = 96;

// Marks the trail of the full set aura (in the skill number of the effect), which is drawn black.
inline constexpr int BlackAuraTrail = 0xB5E7;

constexpr bool IsBattlePiece(int itemType, int itemsPerGroup)
{
    if (itemType < 0 || itemsPerGroup <= LastNumber)
    {
        return false;
    }

    const int group = itemType / itemsPerGroup;
    const int number = itemType % itemsPerGroup;
    return group >= FirstGroup && group <= LastGroup && number >= FirstNumber && number <= LastNumber;
}

// The item type of the piece a Battle piece is a copy of; any other item type is returned unchanged.
constexpr int GetOriginalType(int itemType, int itemsPerGroup)
{
    if (!IsBattlePiece(itemType, itemsPerGroup))
    {
        return itemType;
    }

    const int number = itemType % itemsPerGroup;
    return itemType - number + OriginalNumbers[number - FirstNumber];
}

constexpr int GetPieceCount(int itemType, int itemsPerGroup)
{
    const int number = itemType % itemsPerGroup;
    return number == SacredNumber || number == StormCrowNumber ? 4 : 5;
}
} // namespace GameLogic::Items::BattleSet
