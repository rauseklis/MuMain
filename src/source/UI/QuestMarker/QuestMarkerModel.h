// The 3D marks above quest NPCs: a blue question mark and a green exclamation mark. The shapes are built from code,
// so there are no model or image files, and they are handed out as coloured quads.
#pragma once

#include <cstdint>
#include <vector>

namespace UI::QuestMarker
{
enum class Shape
{
    Question,
    Exclamation,
};

struct Point
{
    float x;             // to the right
    float y;             // upwards
    std::uint32_t color; // packed ABGR, like the renderer's vertices
    float depth = 0.f;   // towards the viewer, measured from the middle of the mark
};

// Replaces `out` with the mark turned by `yaw` radians around its upright axis: every four points are one quad,
// counter-clockwise, ordered from the farthest to the nearest. The mark is `height` units tall, centred on
// `centerX` and standing on `bottomY`.
void BuildMarker(Shape shape, float yaw, float centerX, float bottomY, float height, std::vector<Point>& out);
} // namespace UI::QuestMarker
