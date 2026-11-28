#include "stdafx.h"
#include "Engine/Object/FallenAngels.h"
#include "Engine/AI/ZzzAI.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzOpenData.h"
#include "Render/Effects/ZzzEffect.h"
#include "Render/Models/ZzzBMD.h"
#include "Render/Terrain/ZzzLodTerrain.h"
#include "Render/Textures/ZzzOpenglUtil.h"
#include "Core/Time/FrameTiming.h"

#include <algorithm>

namespace
{
struct FallenAngelLook
{
    EMonsterType monster;
    EMonsterModelType bodyModel; // the Chaos Castle body
    int bodyType;                // MODEL_CHAOS_CASTLE_KNIGHT / _ELF / _WIZARD
    int weapon;                  // right hand; the left hand stays empty
    bool archer;                 // shoots an arrow with its normal attack
    int attackAction;            // the swing of its body which looks like a plain hit
};

// The Chaos Castle has only three bodies (Knight, Elf, Wizard). The Lord uses the Knight body, the Summoner the Wizard
// body; the weapon and the skill tell them apart. The plain hit is ATTACK1 of the Knight body (its ATTACK2 is a skill
// strike) and ATTACK2 of the Wizard body (its ATTACK1 is the forward cast the Chaos Castle shows as a laser); the two
// attacks of the Elf body are the same.
constexpr FallenAngelLook FALLEN_ANGEL_LOOKS[] = {
    {MONSTER_FALLEN_KNIGHT, MONSTER_MODEL_CHAOSCASTLE_KNIGHT, MODEL_CHAOS_CASTLE_KNIGHT,
     MODEL_DIVINE_SWORD_OF_ARCHANGEL, false, MONSTER01_ATTACK1},
    {MONSTER_FALLEN_LORD, MONSTER_MODEL_CHAOSCASTLE_KNIGHT, MODEL_CHAOS_CASTLE_KNIGHT,
     MODEL_DIVINE_SCEPTER_OF_ARCHANGEL, false, MONSTER01_ATTACK1},
    {MONSTER_FALLEN_ELF, MONSTER_MODEL_CHAOSCASTLE_ELF, MODEL_CHAOS_CASTLE_ELF, MODEL_DIVINE_CB_OF_ARCHANGEL, true,
     MONSTER01_ATTACK2},
    {MONSTER_FALLEN_WIZARD, MONSTER_MODEL_CHAOSCASTLE_WIZARD, MODEL_CHAOS_CASTLE_WIZARD,
     MODEL_DIVINE_STAFF_OF_ARCHANGEL, false, MONSTER01_ATTACK2},
    {MONSTER_FALLEN_SUMMONER, MONSTER_MODEL_CHAOSCASTLE_WIZARD, MODEL_CHAOS_CASTLE_WIZARD,
     MODEL_DIVINE_STICK_OF_ARCHANGEL, false, MONSTER01_ATTACK2},
};

// The flying pose: an eighth action added to the Chaos Castle bodies (which have seven: stop 1, stop 2, walk, attack
// 1, attack 2, shock, die). It is their standing pose with the legs of the Archangel, whose only pose flies with one
// knee bent. The bodies share the skeleton with the Archangel, so its leg bones fit. The real Chaos Castle monsters
// never use this action.
constexpr int CHAOS_CASTLE_ACTIONS = 7;
constexpr int FLY_ACTION = CHAOS_CASTLE_ACTIONS;
constexpr int LEG_BONES[] = {3, 4, 5, 6, 7, 8, 10, 11, 12, 13, 14, 15}; // thigh, calf, foot, toes; left and right

// The Chaos Castle monsters are drawn at 0.9.
constexpr float BODY_SCALE = 0.9f;

// Hover: a bit lower than the first test (130), with a slow bob.
constexpr float HOVER_HEIGHT = 100.f;
constexpr float HOVER_BOB = 10.f;
constexpr float HOVER_BOB_SPEED = 0.0025f;
constexpr float DEATH_FALL_SPEED = 8.f; // units per frame at the original 25 FPS

// The body is drawn with this share of the terrain light. A Chaos Castle body takes its light from the terrain
// (BodyLight in ZzzObject.cpp), not from c->Light: with LightEnable off it is 0.1 x terrain + o->Light, so o->Light is
// set to the rest. The weapons keep the normal light so the Archangel weapons still shine.
constexpr float BODY_LIGHT_FACTOR = 0.3f;
constexpr float BODY_LIGHT_WITHOUT_TERRAIN = 0.1f;
constexpr float WING_LIGHT_FACTOR = 0.45f;

// The ember colour of the Kalima monsters (the same as the dark skeletons, rauseklis/MuMain#182).
constexpr float EMBER_LIGHT_RED = 1.f;
constexpr float EMBER_LIGHT_GREEN = 0.45f;
constexpr float EMBER_LIGHT_BLUE = 0.12f;

// The pulsing ember glow in the head.
constexpr int HEAD_BONE = 20; // Bip01 Head of the Chaos Castle bodies
constexpr float HEAD_GLOW_SCALE = 1.2f;
constexpr float HEAD_GLOW_PULSE_SPEED = 0.002f;
constexpr float HEAD_GLOW_MIN = 0.5f;
constexpr float HEAD_GLOW_PULSE = 0.3f;

// The wings are mesh 3 of the Archangel model (Data\Npc\BloodCastle01.bmd, texture ju01_R.jpg), skinned to bone 45
// only. The Archangel has the same skeleton as the Chaos Castle bodies, but its only pose leans forward low over the
// ground (pelvis at 17, the standing Chaos Castle pelvis at 107), so the wing bone is moved to keep the place it has
// relative to the back (Bip01 Spine1) of the Archangel, on the back of the monster. The wings then follow its back.
constexpr int WING_MESH = 3;
constexpr int WING_BONE = 45;
constexpr int BACK_BONE = 18; // Bip01 Spine1 in both models

// The inverse of a bone matrix (rotation and position only; the bones of Animation without Translate carry no scale).
void InvertBoneMatrix(const float in[3][4], float out[3][4])
{
    for (int r = 0; r < 3; ++r)
    {
        for (int c = 0; c < 3; ++c)
        {
            out[r][c] = in[c][r];
        }
    }

    for (int r = 0; r < 3; ++r)
    {
        out[r][3] = -(out[r][0] * in[0][3] + out[r][1] * in[1][3] + out[r][2] * in[2][3]);
    }
}

const FallenAngelLook* FindLook(int monsterIndex)
{
    for (const FallenAngelLook& look : FALLEN_ANGEL_LOOKS)
    {
        if (look.monster == monsterIndex)
        {
            return &look;
        }
    }

    return nullptr;
}

bool IsLegBone(int bone)
{
    for (const int leg : LEG_BONES)
    {
        if (leg == bone)
        {
            return true;
        }
    }

    return false;
}

void CopyVector4(const vec4_t from, vec4_t to)
{
    for (int i = 0; i < 4; ++i)
    {
        to[i] = from[i];
    }
}

// Adds the flying pose to a Chaos Castle body, once per loaded model (a model loaded again starts without it).
void EnsureFlyAction(BMD* body)
{
    const BMD* angel = &Models[MODEL_NPC_ARCHANGEL];
    const bool bodyLoaded = body->Actions != nullptr && body->Bones != nullptr;
    const bool angelLoaded = angel->NumActions >= 1 && angel->Actions != nullptr && angel->Bones != nullptr;
    if (body->NumActions != CHAOS_CASTLE_ACTIONS || !bodyLoaded || !angelLoaded)
    {
        return;
    }

    const Action_t& stop = body->Actions[MONSTER01_STOP1];
    const int keys = stop.NumAnimationKeys;
    const int angelKeys = angel->Actions[0].NumAnimationKeys;
    if (keys <= 0 || angelKeys <= 0)
    {
        return;
    }

    auto* actions = new Action_t[CHAOS_CASTLE_ACTIONS + 1]();
    for (int i = 0; i < CHAOS_CASTLE_ACTIONS; ++i)
    {
        actions[i] = body->Actions[i];
    }
    actions[FLY_ACTION] = stop;
    actions[FLY_ACTION].LockPositions = false; // the positions array belongs to the stop action
    actions[FLY_ACTION].Positions = nullptr;

    for (int i = 0; i < body->NumBones; ++i)
    {
        Bone_t* bone = &body->Bones[i];
        if (bone->Dummy || bone->BoneMatrixes == nullptr)
        {
            continue;
        }

        auto* matrixes = new BoneMatrix_t[CHAOS_CASTLE_ACTIONS + 1]();
        for (int j = 0; j < CHAOS_CASTLE_ACTIONS; ++j)
        {
            matrixes[j] = bone->BoneMatrixes[j];
        }

        const BoneMatrix_t& from = bone->BoneMatrixes[MONSTER01_STOP1];
        const BoneMatrix_t* angelLeg = nullptr;
        const Bone_t* angelBone = i < angel->NumBones ? &angel->Bones[i] : nullptr;
        if (IsLegBone(i) && angelBone != nullptr && !angelBone->Dummy && angelBone->BoneMatrixes != nullptr)
        {
            const BoneMatrix_t* angelPose = &angelBone->BoneMatrixes[0];
            if (angelPose->Rotation != nullptr && angelPose->Quaternion != nullptr)
            {
                angelLeg = angelPose;
            }
        }

        BoneMatrix_t& fly = matrixes[FLY_ACTION];
        fly.Position = new vec3_t[keys]();
        fly.Rotation = new vec3_t[keys]();
        fly.Quaternion = new vec4_t[keys]();
        for (int k = 0; k < keys; ++k)
        {
            if (from.Position != nullptr)
            {
                VectorCopy(from.Position[k], fly.Position[k]);
            }

            if (angelLeg != nullptr)
            {
                const int angelKey = k * angelKeys / keys;
                VectorCopy(angelLeg->Rotation[angelKey], fly.Rotation[k]);
                CopyVector4(angelLeg->Quaternion[angelKey], fly.Quaternion[k]);
            }
            else if (from.Rotation != nullptr && from.Quaternion != nullptr)
            {
                VectorCopy(from.Rotation[k], fly.Rotation[k]);
                CopyVector4(from.Quaternion[k], fly.Quaternion[k]);
            }
        }

        delete[] bone->BoneMatrixes;
        bone->BoneMatrixes = matrixes;
    }

    delete[] body->Actions;
    body->Actions = actions;
    body->NumActions = CHAOS_CASTLE_ACTIONS + 1;
}

bool HeadPosition(const OBJECT* o, vec3_t position)
{
    const BMD* b = &Models[o->Type];
    if (o->BoneTransform == nullptr || HEAD_BONE >= b->NumBones)
    {
        return false;
    }

    vec3_t offset, local;
    Vector(0.f, 0.f, 0.f, offset);
    VectorTransform(offset, o->BoneTransform[HEAD_BONE], local);
    VectorScale(local, o->Scale, local);
    VectorAdd(local, o->Position, position);
    return true;
}
} // namespace

CHARACTER* CreateFallenAngel(EMonsterType type, int key, int positionX, int positionY)
{
    const FallenAngelLook* look = FindLook(type);
    if (look == nullptr)
    {
        return nullptr;
    }

    OpenNpc(MODEL_NPC_ARCHANGEL); // for the wings and the flying legs
    OpenMonsterModel(look->bodyModel);
    EnsureFlyAction(&Models[look->bodyType]);
    CHARACTER* c = CreateCharacter(key, look->bodyType, positionX, positionY);
    c->Object.Scale = BODY_SCALE;
    c->Object.LightEnable = false; // see BODY_LIGHT_FACTOR
    c->Weapon[0].Type = look->weapon;
    c->Weapon[0].Level = 0;
    c->Weapon[1].Type = -1;
    c->Weapon[1].Level = 0;
    c->Blood = true;
    return c;
}

bool IsFallenAngel(int monsterIndex)
{
    return FindLook(monsterIndex) != nullptr;
}

bool IsFallenAngelArcher(int monsterIndex)
{
    const FallenAngelLook* look = FindLook(monsterIndex);
    return look != nullptr && look->archer;
}

int GetFallenAngelAttackAction(int monsterIndex)
{
    const FallenAngelLook* look = FindLook(monsterIndex);
    return look != nullptr ? look->attackAction : MONSTER01_ATTACK1;
}

void SetFallenAngelIdle(CHARACTER* c)
{
    OBJECT* o = &c->Object;
    BMD* body = &Models[o->Type];
    EnsureFlyAction(body);
    const int idle = body->NumActions > FLY_ACTION ? FLY_ACTION : MONSTER01_STOP1;
    SetAction(o, idle);
}

void HoverFallenAngel(CHARACTER* c, OBJECT* o)
{
    if (!IsFallenAngel(c->MonsterIndex))
    {
        return;
    }

    const float ground = RequestTerrainHeight(o->Position[0], o->Position[1]);
    if (c->Dead > 0)
    {
        // A dying fallen angel sinks down to the ground instead of hanging in the air.
        o->Position[2] = std::max(ground, o->Position[2] - DEATH_FALL_SPEED * FPS_ANIMATION_FACTOR);
        return;
    }

    // Standing or walking it shows the flying pose (SetPlayerStop and SetPlayerWalk set the standing pose or keep it).
    const int action = o->CurrentAction;
    if (action == MONSTER01_STOP1 || action == MONSTER01_STOP2 || action == MONSTER01_WALK)
    {
        SetFallenAngelIdle(c);
    }

    const float bob = sinf(static_cast<float>(WorldTime) * HOVER_BOB_SPEED) * HOVER_BOB;
    o->Position[2] = ground + HOVER_HEIGHT + bob;
}

void ApplyFallenAngelLight(CHARACTER* c, OBJECT* o, vec3_t terrainLight)
{
    if (!IsFallenAngel(c->MonsterIndex))
    {
        return;
    }

    o->LightEnable = false;
    VectorScale(terrainLight, BODY_LIGHT_FACTOR - BODY_LIGHT_WITHOUT_TERRAIN, o->Light);
    Vector(terrainLight[0], terrainLight[1], terrainLight[2], c->Light);

    if (c->Dead > 0)
    {
        return;
    }

    vec3_t position;
    if (!HeadPosition(o, position))
    {
        return;
    }

    const float luminosity =
        sinf(static_cast<float>(WorldTime) * HEAD_GLOW_PULSE_SPEED) * HEAD_GLOW_PULSE + HEAD_GLOW_MIN;
    vec3_t light;
    Vector(luminosity * EMBER_LIGHT_RED, luminosity * EMBER_LIGHT_GREEN, luminosity * EMBER_LIGHT_BLUE, light);
    CreateSprite(BITMAP_LIGHT, position, HEAD_GLOW_SCALE, light, o, static_cast<float>(WorldTime));
    CreateSprite(BITMAP_LIGHT, position, HEAD_GLOW_SCALE, light, o, static_cast<float>(WorldTime));
}

void RenderFallenAngelWings(CHARACTER* c, OBJECT* o)
{
    if (!IsFallenAngel(c->MonsterIndex) || o->Alpha < 0.01f)
    {
        return;
    }

    BMD* b = &Models[MODEL_NPC_ARCHANGEL];
    const bool wingsLoaded = b->Meshs != nullptr && b->NumMeshs > WING_MESH && b->NumBones > WING_BONE;
    const bool bodyLoaded = o->BoneTransform != nullptr && Models[o->Type].NumBones > BACK_BONE;
    if (!wingsLoaded || b->NumActions <= 0 || !bodyLoaded)
    {
        return;
    }

    // Its own bone buffer: the monster's bones are still needed for its weapons and effects.
    static vec34_t wingBones[MAX_BONES];

    vec3_t terrainLight;
    RequestTerrainLight(o->Position[0], o->Position[1], terrainLight);

    b->BodyHeight = 0.f;
    b->ContrastEnable = false;
    b->LightEnable = true;
    VectorScale(terrainLight, WING_LIGHT_FACTOR, b->BodyLight);
    b->BodyScale = o->Scale;
    b->CurrentAction = 0;
    VectorCopy(o->Position, b->BodyOrigin);

    vec3_t headAngle;
    Vector(0.f, 0.f, 0.f, headAngle);
    b->Animation(wingBones, 0.f, 0.f, 0, o->Angle, headAngle, false, false);

    // wing = monster back x (Archangel back)^-1 x Archangel wing. o->BoneTransform holds the monster's bones of this
    // frame (its body was drawn just before, with the same angle and without Translate).
    float archangelBackInverse[3][4];
    float wingOnBack[3][4];
    InvertBoneMatrix(wingBones[BACK_BONE], archangelBackInverse);
    R_ConcatTransforms(archangelBackInverse, wingBones[WING_BONE], wingOnBack);
    R_ConcatTransforms(o->BoneTransform[BACK_BONE], wingOnBack, wingBones[WING_BONE]);

    vec3_t boundingBoxMin, boundingBoxMax;
    Vector(-150.f, -150.f, 0.f, boundingBoxMin);
    Vector(150.f, 150.f, 300.f, boundingBoxMax);
    OBB_t obb{};
    b->Transform(wingBones, boundingBoxMin, boundingBoxMax, &obb, true);

    // Like RenderBody: a mesh whose texture script makes it bright is drawn as its own blend mesh.
    const Mesh_t* m = &b->Meshs[WING_MESH];
    const int blendMesh = (m->m_csTScript != nullptr && m->m_csTScript->getBright()) ? WING_MESH : -1;
    b->BeginRender(o->Alpha);
    b->RenderMesh(WING_MESH, RENDER_TEXTURE, o->Alpha, blendMesh, 1.f);
    b->EndRender();
}
