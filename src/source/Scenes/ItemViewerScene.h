#pragma once

// The item viewer: a separate program (ItemViewer.exe, built from the same code as Main.exe) which shows one item at
// a time on a player mannequin, without a server and without logging in, so a change to how an item looks (model,
// textures, glow, rotation, inventory icon) can be seen before it is merged or deployed. It reuses the character
// selection world as its stage. Main.exe never turns it on.

namespace Scenes::ItemViewer
{
/// Turns the viewer on. Called only by ItemViewer.exe at start-up with its command line:
/// --item <index> or --group <g> --number <n> starts at that item, --class <0-6> picks the body that wears it,
/// --shots <folder> captures a fixed set of pictures there and quits, --game <folder> reads the data from that game
/// folder. Returns false (after telling the user) when no game folder with the data is found.
bool Enable(const wchar_t* commandLine);

/// Whether this program is the item viewer.
bool IsEnabled();

/// Moves the viewer one frame: keys, the shown item and the mannequin that wears it, and the world around it.
void Move();

/// Draws the viewer. Returns false until the stage is loaded.
bool Render();
} // namespace Scenes::ItemViewer
