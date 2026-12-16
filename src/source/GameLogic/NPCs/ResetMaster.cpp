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

// The aura: streams of light which wind up around him, blue and emerald in turn, each with a fading tail.
constexpr int AuraStreams = 6;
constexpr int AuraTailLength = 7;
constexpr float AuraTailStep = 0.022f;
constexpr float AuraRiseSeconds = 5.f;
constexpr float AuraTurns = 1.6f;
constexpr float AuraRadius = 72.f;
constexpr float AuraBottom = 5.f;
constexpr float AuraHeight = 215.f;
constexpr float AuraMoteSize = 0.62f;
constexpr float AuraGroundSize = 3.2f;
constexpr float AuraBlue[3] = {0.15f, 0.42f, 1.f};
constexpr float AuraEmerald[3] = {0.08f, 0.95f, 0.45f};
constexpr float TwoPi = 6.2831853f;

int s_talkTargetKey = NoTalkTarget;

void RenderAura(OBJECT* o)
{
    const float seconds = static_cast<float>(WorldTime) * 0.001f;
    vec3_t position;
    vec3_t light;

    for (int stream = 0; stream < AuraStreams; ++stream)
    {
        const float offset = static_cast<float>(stream) / AuraStreams;
        const float* colour = stream % 2 == 0 ? AuraBlue : AuraEmerald;
        const float head = fmodf(seconds / AuraRiseSeconds + offset, 1.f);
        for (int segment = 0; segment < AuraTailLength; ++segment)
        {
            const float t = head - static_cast<float>(segment) * AuraTailStep;
            if (t < 0.f)
            {
                break;
            }

            // Wider at the hem, closer at the head, and dark at both ends of the climb so nothing pops in or out.
            const float angle = (t * AuraTurns + offset) * TwoPi;
            const float radius = AuraRadius * (1.f - 0.35f * t) * o->Scale;
            const float tail = 1.f - static_cast<float>(segment) / AuraTailLength;
            const float strength = sinf(t * TwoPi * 0.5f) * tail * tail;
            Vector(o->Position[0] + cosf(angle) * radius, o->Position[1] + sinf(angle) * radius,
                   o->Position[2] + (AuraBottom + t * AuraHeight) * o->Scale, position);
            Vector(colour[0] * strength, colour[1] * strength, colour[2] * strength, light);
            CreateSprite(BITMAP_LIGHT, position, AuraMoteSize * (0.5f + 0.5f * tail), light, o);
        }
    }

    // A pool of light at his feet, drifting between the two colours.
    const float mix = 0.5f + 0.5f * sinf(seconds * 0.8f);
    Vector(o->Position[0], o->Position[1], o->Position[2] + AuraBottom, position);
    for (int i = 0; i < 3; ++i)
    {
        light[i] = 0.45f * (AuraBlue[i] * mix + AuraEmerald[i] * (1.f - mix));
    }
    CreateSprite(BITMAP_LIGHT, position, AuraGroundSize, light, o);
}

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

    RenderAura(o);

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
