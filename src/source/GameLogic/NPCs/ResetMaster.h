#pragma once

// Raymond the Reset Master (NPC 371) and his own model, Data\NPC\Raymond.bmd: how he is created, how he idles, and the
// bow he gives when the reset window opens. All of it is cosmetic and local to this client: the server alone decides
// about resets. Monster 506 of the Imperial Guardian is also called Raymond and has nothing to do with this.

struct CHARACTER;
struct OBJECT;

namespace GameLogic::NPCs::ResetMaster
{
// The clips of Raymond.bmd.
constexpr int ActionIdle = 0;
constexpr int ActionReversal = 1; // lifts and turns the hourglass
constexpr int ActionGreeting = 2; // bows
constexpr int ActionCount = 3;

/// Creates Raymond with his own model. Returns nullptr when the model could not be loaded, so that the caller can show
/// the look he had before.
CHARACTER* Create(int key, int positionX, int positionY);

/// Picks the clip which follows a finished one. Does nothing for other objects.
void ChooseNextAction(OBJECT* o);

/// Remembers which NPC the player last talked to, by its index in CharactersClient (-1 for none): the server's answer
/// which opens the reset window does not name it.
void RememberTalkTarget(int characterIndex);

/// Soft cyan glow on the moonstone and the hourglass, once per rendered frame. Does nothing for other objects.
void RenderGlow(OBJECT* o);

/// The bow to the player, once per talk, when the NPC talked to is Raymond and still there.
void Greet();
} // namespace GameLogic::NPCs::ResetMaster
