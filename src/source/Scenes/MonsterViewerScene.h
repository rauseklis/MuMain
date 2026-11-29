#pragma once

// The monster viewer: a separate program (MonsterViewer.exe, built from the same code as Main.exe) which shows one
// monster at a time without a server, so a change to how monsters look can be seen before it ships. It reuses the
// character selection world as its stage. Main.exe never turns it on.

namespace Scenes::MonsterViewer
{
/// Turns the viewer on. Called only by MonsterViewer.exe at start-up with its command line:
/// --monster <number> starts at that monster, --shots <folder> captures a fixed set of pictures there and quits,
/// --game <folder> reads the monsters from that game folder. Returns false (after telling the user) when no game
/// folder with the monsters is found.
bool Enable(const wchar_t* commandLine);

/// Whether this program is the monster viewer.
bool IsEnabled();

/// Moves the viewer one frame: keys, the shown monster and its action, and the world around it.
void Move();

/// Draws the viewer. Returns false until the stage is loaded.
bool Render();
} // namespace Scenes::MonsterViewer
