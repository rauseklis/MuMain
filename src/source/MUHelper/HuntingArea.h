#pragma once

// The MU Helper's hunting area: the square of the hunting range around the spot where the helper was started.
// Range 1 is one tile in every direction, diagonals included.
namespace MUHelper::HuntingArea
{

struct Tile
{
    int x;
    int y;
};

// Straight-line distance in tiles, rounded up.
[[nodiscard]] int Distance(Tile from, Tile to);

// True when the monster stands on a tile at most huntingRange tiles from the start in each direction. Where it is
// walking to does not count: a far monster running at the character has the character's tile as its destination.
[[nodiscard]] bool Contains(Tile start, int huntingRange, Tile monster);

// Self Defense switches to a monster only when it attacks the character, and only inside the hunting area unless
// Long-Range Counter Attack is on.
[[nodiscard]] bool ShouldDefendAgainst(bool selfDefense, bool isAttacking, bool insideArea,
                                       bool longRangeCounterAttack);

} // namespace MUHelper::HuntingArea
