#pragma once

#include <utility>
#include <vector>

namespace UI::Options
{
using DisplayResolution = std::pair<int, int>;

// The resolutions offered in the options window: the sizes players actually use plus the original MU ones, that
// fit inside the given desktop size, ordered from smallest to largest.
std::vector<DisplayResolution> ApprovedResolutionsFor(int desktopWidth, int desktopHeight);

// Orders resolutions by total pixel count, ties by width, so the list reads the same on every run.
void SortByPixelCount(std::vector<DisplayResolution>& resolutions);
} // namespace UI::Options
