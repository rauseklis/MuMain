// The 3D marks above quest NPCs: a blue question mark and a green exclamation mark. The shapes are built from code,
// so there are no model or image files, and they are flattened to coloured quads for the 2D overlay.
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
    float x;             // screen pixels, to the right
    float y;             // screen pixels, upwards
    std::uint32_t color; // packed ABGR, like the renderer's vertices
};

// Replaces `out` with the mark turned by `yaw` radians around its upright axis: every four points are one quad,
// counter-clockwise, ordered from the farthest to the nearest. The mark is `height` pixels tall, centred on
// `centerX` and standing on `bottomY`.
void BuildMarker(Shape shape, float yaw, float centerX, float bottomY, float height, std::vector<Point>& out);
} // namespace UI::QuestMarker
