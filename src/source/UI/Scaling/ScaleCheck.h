#pragma once

// Resolution check: a one-shot debug run that resizes the window through every approved resolution, shows each
// major screen it can reach and saves a PNG of it plus the computed scale numbers, so scaling can be judged from
// pictures instead of from the code. Switched on by `ScaleCheck=1` under [UI] in config.ini or `--scale-check` on
// the command line; off (and free) otherwise. See docs/resolution-scaling.md.
namespace UI::Scaling::ScaleCheck
{
// Reads the switches. Call once at startup, after the command line and config.ini are available.
void Initialise();

bool IsActive();

// Called every rendered frame, before and after the frame is drawn.
void BeforeFrame();
void AfterFrame();

// While the loading screen is being captured, draws it in place of the current scene. Returns true when it drew.
bool RenderOverride();
} // namespace UI::Scaling::ScaleCheck
