#pragma once

// The fightable Blood Castle angels (monsters 1119 and 1120): the Archangel and the Messenger of Archangel with the
// same models as the quest NPCs (232 and 233), but as real monsters that can be targeted, fight and die. The two
// models only have an idle animation, so the monster actions (walk, attack, hit, die) are copies of it.

struct CHARACTER;

constexpr int MONSTER_BC_ANGEL_ARCHANGEL = 1119;
constexpr int MONSTER_BC_ANGEL_MESSENGER = 1120;

/// Creates the angel for the monster number, or returns nullptr when it is not one of them.
CHARACTER* CreateBloodCastleAngel(EMonsterType type, int key, int positionX, int positionY);

/// Whether the monster number is one of the fightable Blood Castle angels.
bool IsBloodCastleAngel(int monsterIndex);
