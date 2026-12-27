#pragma once

// How the armour of the Battle sets is painted: dark stone split by molten cracks (shader battle_armor).
// The values are set while a piece is drawn and read by the mesh renderer.
namespace UI::Items::BattleLook
{
// True while the pieces of a Battle set are drawn with their own shader.
inline bool MaterialDraw = false;

// How many cells the cracks cut a texture into. Helmets carry fewer, so that the head does not look busy.
inline constexpr float BodyCrackCells = 4.f;
inline constexpr float HelmCrackCells = 2.f;
inline float CrackCells = BodyCrackCells;

// How much of a piece's own light and shade shows, per set in the order of the Battle numbers 90 to 96:
// 1 as painted, less for sets whose textures are too light to read as black (Guardian, Red Wing).
inline constexpr float SetPaint[] = {1.f, 1.f, 0.45f, 0.45f, 1.f, 1.f, 1.f};
inline float Paint = 1.f;

// While an item is drawn with another model than its own (the Rage Fighter armour in the inventory):
// the Battle model it stands for, otherwise -1.
inline int DrawnFor = -1;
} // namespace UI::Items::BattleLook
