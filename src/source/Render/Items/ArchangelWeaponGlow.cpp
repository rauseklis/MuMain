#include "stdafx.h"
#include "Render/Items/ArchangelWeaponGlow.h"
#include "Core/Globals/_enum.h"
#include "Render/Models/ZzzBMD.h"
#include "Render/Sprites/GlobalBitmap.h"
#include "Render/Effects/ZzzEffect.h"
#include "Render/Textures/ZzzOpenglUtil.h"
#include <span>

namespace Render::Items::ArchangelGlow
{
namespace
{
// A row of light points in the weapon's own coordinates: `count` points from `start`, `step` apart.
struct GlowLine
{
    vec3_t start;
    vec3_t step;
    int count;
};

// The lines follow the middle of each mesh (bone 0 of Data/Item/Archangelus.bmd, Bow19.bmd and saint.bmd),
// measured the same way as the Divine Staff's original line, which runs along x at y = -40.
constexpr GlowLine StickLines[] = {
    {{-100.f, 12.f, 0.f}, {25.f, 0.f, 0.f}, 9}, // the shaft, end to end
};
constexpr GlowLine CrossbowLines[] = {
    {{-180.f, 10.f, 15.f}, {25.f, 0.f, 0.f}, 6},  // across the bow
    {{-118.f, -25.f, 15.f}, {0.f, 30.f, 0.f}, 6}, // along the stock
};
constexpr GlowLine ScepterLines[] = {
    {{0.f, -90.f, 0.f}, {0.f, 30.f, 0.f}, 7}, // the shaft, from the head to the pommel
};

// The Divine Staff's look: a warm orange light on each point and a faint white sparkle on about a third of them.
constexpr float LightRed = 1.f;
constexpr float LightGreen = 0.3f;
constexpr float LightBlue = 0.1f;
constexpr float LightScale = 2.f;
constexpr float SparkleBrightness = 0.4f;
constexpr float SparkleScale = 0.6f;
constexpr int SparkleEveryFrames = 3;
constexpr int FullTurnDegrees = 360;

std::span<const GlowLine> LinesFor(int modelType)
{
    switch (modelType)
    {
    case MODEL_DIVINE_STICK_OF_ARCHANGEL:
        return StickLines;
    case MODEL_DIVINE_CB_OF_ARCHANGEL:
        return CrossbowLines;
    case MODEL_DIVINE_SCEPTER_OF_ARCHANGEL:
        return ScepterLines;
    default:
        return {};
    }
}

void EmitPoint(BMD* model, OBJECT* owner, float (*weaponBone)[4], vec3_t localPosition, vec3_t light)
{
    vec3_t position;
    model->TransformPosition(weaponBone, localPosition, position, true);

    if (rand_fps_check(SparkleEveryFrames))
    {
        vec3_t sparkleLight = {SparkleBrightness, SparkleBrightness, SparkleBrightness};
        CreateSprite(BITMAP_SHINY + 1, position, SparkleScale, sparkleLight, owner,
                     static_cast<float>(rand() % FullTurnDegrees));
    }
    CreateSprite(BITMAP_LIGHT, position, LightScale, light, owner);
}
} // namespace

void Emit(BMD* model, OBJECT* owner, int modelType, float luminosity, float (*weaponBone)[4])
{
    if (model == nullptr || weaponBone == nullptr)
        return;

    vec3_t light = {luminosity * LightRed, luminosity * LightGreen, luminosity * LightBlue};
    for (const GlowLine& line : LinesFor(modelType))
    {
        for (int i = 0; i < line.count; ++i)
        {
            vec3_t localPosition;
            for (int axis = 0; axis < 3; ++axis)
                localPosition[axis] = line.start[axis] + line.step[axis] * static_cast<float>(i);
            EmitPoint(model, owner, weaponBone, localPosition, light);
        }
    }
}
} // namespace Render::Items::ArchangelGlow
