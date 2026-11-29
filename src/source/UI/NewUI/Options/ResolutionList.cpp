#include "UI/NewUI/Options/ResolutionList.h"

#include <algorithm>
#include <array>

namespace
{
constexpr std::array<UI::Options::DisplayResolution, 15> kApprovedResolutions = {{
    {640, 480},
    {800, 600},
    {1024, 768},
    {1280, 720},
    {1280, 1024},
    {1366, 768},
    {1440, 900},
    {1536, 864},
    {1600, 900},
    {1680, 1050},
    {1920, 1080},
    {2560, 1080},
    {2560, 1440},
    {3440, 1440},
    {3840, 2160},
}};

long long PixelCount(const UI::Options::DisplayResolution& resolution)
{
    return static_cast<long long>(resolution.first) * resolution.second;
}
} // namespace

void UI::Options::SortByPixelCount(std::vector<DisplayResolution>& resolutions)
{
    std::sort(resolutions.begin(), resolutions.end(),
              [](const DisplayResolution& left, const DisplayResolution& right)
              {
                  if (PixelCount(left) != PixelCount(right))
                      return PixelCount(left) < PixelCount(right);
                  return left.first < right.first;
              });
}

std::vector<UI::Options::DisplayResolution> UI::Options::ApprovedResolutionsFor(int desktopWidth, int desktopHeight)
{
    std::vector<DisplayResolution> resolutions;
    for (const DisplayResolution& resolution : kApprovedResolutions)
    {
        if (resolution.first <= desktopWidth && resolution.second <= desktopHeight)
            resolutions.push_back(resolution);
    }
    SortByPixelCount(resolutions);
    return resolutions;
}
