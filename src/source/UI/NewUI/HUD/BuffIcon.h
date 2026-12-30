#pragma once

#include "Core/Globals/_enum.h"

// Draws the icon of a buff out of the status icon sheets, which the buff window loads.
namespace UI::Buffs::Icon
{
// One cell of the icon sheets, in texels of the original art.
constexpr float SourceWidth = 20.0f;
constexpr float SourceHeight = 28.0f;

void Render(eBuffState buff, float x, float y, float width, float height);
} // namespace UI::Buffs::Icon
