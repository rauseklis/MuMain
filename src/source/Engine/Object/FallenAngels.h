#pragma once

// The fallen angels (monsters 1114-1118): the Chaos Castle warrior bodies with the white wings of the Blood Castle
// Archangel, an Archangel weapon in the right hand (the left hand stays empty), in dark grey armour with a grey shine
// and a blue glow in the head, and hovering above the ground. The server decides which skill their attacks show: the
// Knight hits normally, the Lord shows Force, the Elf shoots a single arrow, the Wizard Energy Ball and the Summoner
// Drain Life.

struct CHARACTER;
struct OBJECT;

/// Creates the fallen angel for the monster number, or returns nullptr when it is not one of them.
CHARACTER* CreateFallenAngel(EMonsterType type, int key, int positionX, int positionY);

/// Whether the monster number is one of the fallen angels.
bool IsFallenAngel(int monsterIndex);

/// Whether the fallen angel shoots arrows with its normal attack (the Elf).
bool IsFallenAngelArcher(int monsterIndex);

/// The attack action of the fallen angel's body which looks like a plain hit.
int GetFallenAngelAttackAction(int monsterIndex);

/// Shows the flying pose of a fallen angel (its standing pose with bent knees), for standing and moving.
void SetFallenAngelIdle(CHARACTER* c);

/// Gives the body of a fallen angel bent knees in all its actions but dying (attacks and hits too). Call right before
/// its bones are animated and StraightenFallenAngelLegs right after: the real Chaos Castle monsters share the body.
/// Both do nothing for other characters.
void BendFallenAngelLegs(const CHARACTER* c);
void StraightenFallenAngelLegs(const CHARACTER* c);

/// Lifts a living fallen angel above the ground with a gentle bob. Called every frame before the body is placed.
void HoverFallenAngel(CHARACTER* c, OBJECT* o);

/// Lights the body of a fallen angel dark grey (it follows the terrain light: day, night, torches) and draws the blue
/// glow in its head. terrainLight is the light of the terrain at its position. Does nothing for other characters.
void ApplyFallenAngelLight(CHARACTER* c, OBJECT* o, vec3_t terrainLight);

/// Draws the grey shine of the armour of a fallen angel and the Archangel wings on its back. Call right after its
/// body is drawn.
void RenderFallenAngelWings(CHARACTER* c, OBJECT* o);
