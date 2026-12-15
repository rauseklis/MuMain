#include "stdafx.h"
#include "GameLogic/NPCs/ResetMaster.h"

#include "Engine/AI/ZzzAI.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzOpenData.h"
#include "Render/Effects/ZzzEffect.h"
#include "Render/Models/ZzzBMD.h"
#include "Render/Textures/ZzzOpenglUtil.h"

namespace
{
// One finished idle in this many is followed by the hourglass reversal.
constexpr int IdlesPerReversal = 4;
// The picking and name box, around the body only: the staff and the hourglass reach far to the sides and must not take
// clicks meant for a neighbour. The name stands a little above this height, clear of the staff.
constexpr float HalfBodyWidth = 45.f;
constexpr float BodyHeight = 160.f;
constexpr int NoTalkTarget = -1;

// Bones of Raymond.bmd which carry the glow: Moonstone and Hourglass.
constexpr int BoneMoonstone = 7;
constexpr int BoneHourglass = 10;
constexpr float MoonstoneGlowSize = 1.4f;
constexpr float HourglassGlowSize = 1.1f;

int s_talkTargetKey = NoTalkTarget;

bool ModelIsUsable()
{
    const BMD& model = Models[MODEL_NPC_RESET_MASTER];
    return model.NumMeshs > 0 && model.NumActions >= GameLogic::NPCs::ResetMaster::ActionCount;
}
} // namespace

namespace GameLogic::NPCs::ResetMaster
{
CHARACTER* Create(int key, int positionX, int positionY)
{
    OpenNpc(MODEL_NPC_RESET_MASTER);
    if (!ModelIsUsable())
    {
        return nullptr;
    }

    CHARACTER* c = CreateCharacter(key, MODEL_NPC_RESET_MASTER, positionX, positionY);
    Vector(-HalfBodyWidth, -HalfBodyWidth, 0.f, c->Object.BoundingBoxMin);
    Vector(HalfBodyWidth, HalfBodyWidth, BodyHeight, c->Object.BoundingBoxMax);
    return c;
}

void ChooseNextAction(OBJECT* o)
{
    if (o->Type != MODEL_NPC_RESET_MASTER)
    {
        return;
    }

    const bool startReversal = o->CurrentAction == ActionIdle && rand() % IdlesPerReversal == 0;
    SetAction(o, startReversal ? ActionReversal : ActionIdle);
}

void RememberTalkTarget(int characterIndex)
{
    const bool valid = characterIndex >= 0 && characterIndex < MAX_CHARACTERS_CLIENT;
    s_talkTargetKey = valid ? CharactersClient[characterIndex].Key : NoTalkTarget;
}

void RenderGlow(OBJECT* o)
{
    if (o->Type != MODEL_NPC_RESET_MASTER || !ModelIsUsable())
    {
        return;
    }

    BMD* b = &Models[MODEL_NPC_RESET_MASTER];
    if (b->NumBones <= BoneHourglass)
    {
        return;
    }

    VectorCopy(o->Position, b->BodyOrigin);
    b->BodyScale = o->Scale;
    b->Animation(BoneTransform, o->AnimationFrame, o->PriorAnimationFrame, o->PriorAction, o->Angle, o->HeadAngle);

    // A slow breathing pulse, out of step between the two so that they do not blink together.
    const float pulse = 0.75f + 0.25f * sinf(static_cast<float>(WorldTime) * 0.002f);
    const float pulseHourglass = 0.75f + 0.25f * sinf(static_cast<float>(WorldTime) * 0.002f + 1.6f);

    vec3_t origin;
    vec3_t position;
    vec3_t light;
    Vector(0.f, 0.f, 0.f, origin);

    b->TransformPosition(BoneTransform[BoneMoonstone], origin, position, true);
    Vector(0.25f * pulse, 0.7f * pulse, 0.9f * pulse, light);
    CreateSprite(BITMAP_LIGHT, position, MoonstoneGlowSize, light, o);

    b->TransformPosition(BoneTransform[BoneHourglass], origin, position, true);
    Vector(0.25f * pulseHourglass, 0.7f * pulseHourglass, 0.9f * pulseHourglass, light);
    CreateSprite(BITMAP_LIGHT, position, HourglassGlowSize, light, o);
}

void Greet()
{
    const int key = s_talkTargetKey;
    s_talkTargetKey = NoTalkTarget;
    if (key == NoTalkTarget)
    {
        return;
    }

    const int index = FindCharacterIndex(key);
    if (index >= MAX_CHARACTERS_CLIENT || CharactersClient[index].Object.Type != MODEL_NPC_RESET_MASTER)
    {
        return;
    }

    SetAction(&CharactersClient[index].Object, ActionGreeting);
}
} // namespace GameLogic::NPCs::ResetMaster
