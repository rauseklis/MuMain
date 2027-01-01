// Draws the marks above quest NPCs as part of the 3D scene, so that whatever is nearer to the camera than a mark
// (a raised arm, a banner, a wall) covers it, and it grows and shrinks with the camera's zoom.
#pragma once

namespace UI::QuestMarker
{
// To be called between BeginSprite() and EndSprite() of the main scene.
void RenderWorldMarkers();
} // namespace UI::QuestMarker
