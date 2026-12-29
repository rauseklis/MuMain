#pragma once

class CHARACTER;

// Resolves the current attack target tile from the selection (or the ground
// cursor) and records it on the character. Extracted from ZzzInterface.cpp.
namespace GameLogic::Combat
{
    bool CheckTarget(CHARACTER* c);

    // While one of these exists, a cast is made by code (the MU Helper), not by the player: CheckTarget() takes the
    // aim which the caller has set and never reads the mouse, or the character walks to wherever the cursor is.
    class AutomatedAimScope
    {
    public:
        AutomatedAimScope();
        ~AutomatedAimScope();
        AutomatedAimScope(const AutomatedAimScope&) = delete;
        AutomatedAimScope& operator=(const AutomatedAimScope&) = delete;
    };
}
