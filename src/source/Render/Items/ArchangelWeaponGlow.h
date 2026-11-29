#pragma once

class BMD;
class OBJECT;

// The glow along the Divine Stick, Crossbow and Scepter of the Archangel, in the look the original client gives only
// the Divine Staff: light points along the weapon with a sparkle now and then. The original crossbow glow was
// commented out, the scepter had one point at the grip and the stick had none.
namespace Render::Items::ArchangelGlow
{
// Draws the glow of the Divine Stick, Crossbow or Scepter (other models draw nothing). `weaponBone` is the weapon's
// bone 0, which carries the whole mesh.
void Emit(BMD* model, OBJECT* owner, int modelType, float luminosity, float (*weaponBone)[4]);
} // namespace Render::Items::ArchangelGlow
