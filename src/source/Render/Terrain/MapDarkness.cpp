#include "Render/Terrain/MapDarkness.h"

#include <algorithm>

#include "Core/Time/FrameTiming.h"

namespace Render::Terrain::Darkness
{
namespace
{
constexpr int NoWorld = -1;
constexpr float NormalLightFactor = 1.f;

// Kalima is a dark map already, so it only gets 35 % darker: 65 % of the normal light is left.
constexpr float KalimaDarkLightFactor = 0.65f;

// The fade from normal to dark (or back) takes about three seconds:
// 75 frames at the reference animation speed of 25 frames per second.
constexpr float FadeFrames = 75.f;
constexpr float FadeStepPerFrame = (NormalLightFactor - InvasionDarkLightFactor) / FadeFrames;

bool isActive = false;
int darkWorld = NoWorld;
float activeDarkLightFactor = InvasionDarkLightFactor;
float lightFactor = NormalLightFactor;
} // namespace

void SetActive(bool active, int world, float darkLightFactor)
{
    isActive = active;
    darkWorld = active ? world : NoWorld;
    if (active)
    {
        activeDarkLightFactor = darkLightFactor;
    }
}

void Reset()
{
    SetActive(false, NoWorld);
    lightFactor = NormalLightFactor;
}

float UpdateLightFactor(int currentWorld, bool isKalima)
{
    if (isActive && currentWorld != darkWorld)
    {
        // The hero left the dark map; the server sends the state again on re-entry while the event runs.
        Reset();
    }

    const float darkLightFactor = isKalima ? KalimaDarkLightFactor : activeDarkLightFactor;
    const float target = isActive ? darkLightFactor : NormalLightFactor;
    const float step = FadeStepPerFrame * FPS_ANIMATION_FACTOR;
    lightFactor = lightFactor > target ? std::max(target, lightFactor - step) : std::min(target, lightFactor + step);
    return lightFactor;
}
} // namespace Render::Terrain::Darkness
