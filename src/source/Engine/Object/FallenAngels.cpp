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
constexpr int LEG_BONE_COUNT = static_cast<int>(sizeof(LEG_BONES) / sizeof(LEG_BONES[0]));

// The attacks and the hit of a fallen angel also keep the bent knees. These actions are shared with the real Chaos
// Castle monsters, so the bent legs are kept in their own copy of the leg bone data, which is swapped in only while a
// fallen angel is animated (BendFallenAngelLegs / StraightenFallenAngelLegs). The die action keeps its own legs.
struct BentLegs
{
    BMD* body = nullptr;
    BoneMatrix_t* original[LEG_BONE_COUNT] = {};
    BoneMatrix_t* bent[LEG_BONE_COUNT] = {};
};
constexpr int CHAOS_CASTLE_BODIES = 3;
BentLegs g_bentLegs[CHAOS_CASTLE_BODIES];

// The Chaos Castle monsters are drawn at 0.9.
constexpr float BODY_SCALE = 0.9f;

// Hover: a bit lower than the first test (130), with a slow bob.
constexpr float HOVER_HEIGHT = 100.f;
constexpr float HOVER_BOB = 10.f;
constexpr float HOVER_BOB_SPEED = 0.0025f;
constexpr float DEATH_FALL_SPEED = 8.f; // units per frame at the original 25 FPS

// The body is drawn with this share of the terrain light. A Chaos Castle body takes its light from the terrain
// (BodyLight in ZzzObject.cpp), not from c->Light: with LightEnable off it is 0.1 x terrain + o->Light, so o->Light is
// set to the rest. The armour is dark grey: the Chaos Castle armour texture is blue-grey, so the body gets less blue
// light (ARMOUR_TINT) and a grey chrome shine over it (ARMOUR_SHINE). The wings are white and get the full light.
constexpr float BODY_LIGHT_FACTOR = 0.7f;
constexpr float BODY_LIGHT_WITHOUT_TERRAIN = 0.1f;
constexpr float ARMOUR_TINT[3] = {1.f, 0.93f, 0.8f};
constexpr float ARMOUR_SHINE = 0.45f;
constexpr float WING_LIGHT_FACTOR = 1.f;

// The blue glow in the head.
constexpr float GLOW_LIGHT_RED = 0.3f;
constexpr float GLOW_LIGHT_GREEN = 0.6f;
constexpr float GLOW_LIGHT_BLUE = 1.f;

// The pulsing blue glow in the head.
constexpr int HEAD_BONE = 20; // Bip01 Head of the Chaos Castle bodies
constexpr float HEAD_GLOW_SCALE = 2.f;
constexpr float HEAD_GLOW_PULSE_SPEED = 0.002f;
constexpr float HEAD_GLOW_MIN = 0.8f;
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

// Builds the bent leg data of a Chaos Castle body that has the flying pose: for every action but the die action, the
// leg bones get the legs of the Archangel pose (the original positions stay).
void BuildBentLegs(BMD* body, const BMD* angel)
{
    BentLegs* slot = nullptr;
    for (BentLegs& legs : g_bentLegs)
    {
        if (legs.body == body || (slot == nullptr && legs.body == nullptr))
        {
            slot = &legs;
        }
    }

    if (slot == nullptr)
    {
        return;
    }

    // A model loaded again gets new bone data: the old bent copies are ours to free (the die action and the positions
    // they share belonged to the released model and are not freed here).
    for (BoneMatrix_t*& bent : slot->bent)
    {
        if (bent == nullptr)
        {
            continue;
        }

        for (int j = 0; j < CHAOS_CASTLE_ACTIONS + 1; ++j)
        {
            if (j != MONSTER01_DIE)
            {
                delete[] bent[j].Rotation;
                delete[] bent[j].Quaternion;
            }
        }

        delete[] bent;
        bent = nullptr;
    }

    slot->body = body;
    const int angelKeys = angel->Actions[0].NumAnimationKeys;
    for (int l = 0; l < LEG_BONE_COUNT; ++l)
    {
        const int i = LEG_BONES[l];
        slot->original[l] = nullptr;
        if (i >= body->NumBones || i >= angel->NumBones)
        {
            continue;
        }

        Bone_t* bone = &body->Bones[i];
        const Bone_t* angelBone = &angel->Bones[i];
        if (bone->Dummy || bone->BoneMatrixes == nullptr || angelBone->Dummy || angelBone->BoneMatrixes == nullptr)
        {
            continue;
        }

        const BoneMatrix_t& angelLeg = angelBone->BoneMatrixes[0];
        if (angelLeg.Rotation == nullptr || angelLeg.Quaternion == nullptr)
        {
            continue;
        }

        auto* bent = new BoneMatrix_t[CHAOS_CASTLE_ACTIONS + 1]();
        for (int j = 0; j < CHAOS_CASTLE_ACTIONS + 1; ++j)
        {
            bent[j] = bone->BoneMatrixes[j]; // the positions stay shared
            if (j == MONSTER01_DIE)
            {
                continue;
            }

            const int keys = body->Actions[j].NumAnimationKeys;
            bent[j].Rotation = new vec3_t[std::max(keys, 1)]();
            bent[j].Quaternion = new vec4_t[std::max(keys, 1)]();
            for (int k = 0; k < keys; ++k)
            {
                const int angelKey = k * angelKeys / keys;
                VectorCopy(angelLeg.Rotation[angelKey], bent[j].Rotation[k]);
                CopyVector4(angelLeg.Quaternion[angelKey], bent[j].Quaternion[k]);
            }
        }

        slot->original[l] = bone->BoneMatrixes;
        slot->bent[l] = bent;
    }
}

// Swaps the bent leg data in (bend) or out of the body of a fallen angel. Does nothing when the data does not belong
// to the body as it is loaded now.
void SwapLegs(const CHARACTER* c, bool bend)
{
    if (!IsFallenAngel(c->MonsterIndex))
    {
        return;
    }

    const BMD* body = &Models[c->Object.Type];
    for (const BentLegs& legs : g_bentLegs)
    {
        if (legs.body != body || body->Bones == nullptr)
        {
            continue;
        }

        for (int l = 0; l < LEG_BONE_COUNT; ++l)
        {
            const int i = LEG_BONES[l];
            if (legs.original[l] == nullptr || i >= body->NumBones)
            {
                continue;
            }

            BoneMatrix_t*& current = body->Bones[i].BoneMatrixes;
            BoneMatrix_t* from = bend ? legs.original[l] : legs.bent[l];
            if (current == from)
            {
                current = bend ? legs.bent[l] : legs.original[l];
            }
        }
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

    BuildBentLegs(body, angel);
}

// The wings are one stiff mesh on one bone, so they cannot flap. They sway instead: a slow tilt back and forth around
// their root on the back, about the monster's left-right axis.
constexpr float WING_SWAY_DEGREES = 6.f;
constexpr float WING_SWAY_SPEED = 0.002f; // per millisecond of WorldTime: one sway in about 3 seconds

void SwayWings(const OBJECT* o, float wing[3][4])
{
    const float yaw = o->Angle[2] * Q_PI / 180.f;
    const float axis[3] = {cosf(yaw), sinf(yaw), 0.f}; // the model's x axis (its left-right) turned to its facing
    const float angle = sinf(static_cast<float>(WorldTime) * WING_SWAY_SPEED) * WING_SWAY_DEGREES * Q_PI / 180.f;
    const float s = sinf(angle);
    const float c = cosf(angle);
    const float t = 1.f - c;

    // Rotation about the axis (Rodrigues), applied to the wing's orientation; its root (the position) stays.
    const float rotation[3][3] = {
        {t * axis[0] * axis[0] + c, t * axis[0] * axis[1] - s * axis[2], t * axis[0] * axis[2] + s * axis[1]},
        {t * axis[0] * axis[1] + s * axis[2], t * axis[1] * axis[1] + c, t * axis[1] * axis[2] - s * axis[0]},
        {t * axis[0] * axis[2] - s * axis[1], t * axis[1] * axis[2] + s * axis[0], t * axis[2] * axis[2] + c},
    };

    float turned[3][3];
    for (int r = 0; r < 3; ++r)
    {
        for (int col = 0; col < 3; ++col)
        {
            turned[r][col] =
                rotation[r][0] * wing[0][col] + rotation[r][1] * wing[1][col] + rotation[r][2] * wing[2][col];
        }
    }

    for (int r = 0; r < 3; ++r)
    {
        for (int col = 0; col < 3; ++col)
        {
            wing[r][col] = turned[r][col];
        }
    }
}

bool BonePosition(const OBJECT* o, int bone, vec3_t position)
{
    const BMD* b = &Models[o->Type];
    if (o->BoneTransform == nullptr || bone >= b->NumBones)
    {
        return false;
    }

    vec3_t offset, local;
    Vector(0.f, 0.f, 0.f, offset);
    VectorTransform(offset, o->BoneTransform[bone], local);
    VectorScale(local, o->Scale, local);
    VectorAdd(local, o->Position, position);
    return true;
}

// When a fallen angel dies, white feathers burst from its back and drift away (the feather effect of the Stinger Bow,
// MODEL_FEATHER; subtypes 4 and 5 are its subtypes 0 (falls slowly) and 1 (floats) living twice as long, both spin
// and fade out).
constexpr int DEATH_FEATHERS = 20;
constexpr int DEATH_FEATHER_SUBTYPE = 4;
constexpr float DEATH_FEATHER_SCALE = 0.7f;

void ScatterFeathers(OBJECT* o)
{
    vec3_t position;
    if (!BonePosition(o, BACK_BONE, position))
    {
        VectorCopy(o->Position, position);
    }

    vec3_t light;
    Vector(1.f, 1.f, 1.f, light);
    for (int i = 0; i < DEATH_FEATHERS; ++i)
    {
        const int subType = DEATH_FEATHER_SUBTYPE + i % 2;
        CreateEffect(MODEL_FEATHER, position, o->Angle, light, subType, nullptr, -1, 0, 0, 0, DEATH_FEATHER_SCALE);
    }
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

void BendFallenAngelLegs(const CHARACTER* c)
{
    SwapLegs(c, true);
}

void StraightenFallenAngelLegs(const CHARACTER* c)
{
    SwapLegs(c, false);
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
        // The first frame of its death (the death packet sets Dead to 1; MoveCharacter counts it up after this call).
        if (c->Dead == 1.f)
        {
            ScatterFeathers(o);
        }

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
    const float bodyShare = BODY_LIGHT_FACTOR - BODY_LIGHT_WITHOUT_TERRAIN;
    for (int i = 0; i < 3; ++i)
    {
        o->Light[i] = terrainLight[i] * bodyShare * ARMOUR_TINT[i];
    }
    Vector(terrainLight[0], terrainLight[1], terrainLight[2], c->Light);

    if (c->Dead > 0)
    {
        return;
    }

    vec3_t position;
    if (!BonePosition(o, HEAD_BONE, position))
    {
        return;
    }

    const float luminosity =
        sinf(static_cast<float>(WorldTime) * HEAD_GLOW_PULSE_SPEED) * HEAD_GLOW_PULSE + HEAD_GLOW_MIN;
    vec3_t light;
    Vector(luminosity * GLOW_LIGHT_RED, luminosity * GLOW_LIGHT_GREEN, luminosity * GLOW_LIGHT_BLUE, light);
    CreateSprite(BITMAP_LIGHT, position, HEAD_GLOW_SCALE, light, o, static_cast<float>(WorldTime));
    CreateSprite(BITMAP_LIGHT, position, HEAD_GLOW_SCALE, light, o, static_cast<float>(WorldTime));
}

namespace
{
// The shine of the armour: the body once more, as a grey chrome shine over its texture. Its bones of this frame are in
// o->BoneTransform (with the bent legs), so the body is placed again from them.
void ShineArmour(OBJECT* o)
{
    BMD* b = &Models[o->Type];
    if (o->BoneTransform == nullptr || b->Meshs == nullptr || b->NumMeshs <= 0)
    {
        return;
    }

    vec3_t boundingBoxMin, boundingBoxMax;
    Vector(-150.f, -150.f, 0.f, boundingBoxMin);
    Vector(150.f, 150.f, 300.f, boundingBoxMax);
    OBB_t obb{};
    b->BodyScale = o->Scale;
    VectorCopy(o->Position, b->BodyOrigin);
    b->Transform(o->BoneTransform, boundingBoxMin, boundingBoxMax, &obb, true);

    Vector(ARMOUR_SHINE, ARMOUR_SHINE, ARMOUR_SHINE, b->BodyLight);
    b->BeginRender(o->Alpha);
    b->RenderBody(RENDER_CHROME | RENDER_BRIGHT, o->Alpha, o->BlendMesh, o->BlendMeshLight, o->BlendMeshTexCoordU,
                  o->BlendMeshTexCoordV, o->HiddenMesh);
    b->EndRender();
}
} // namespace

void RenderFallenAngelWings(CHARACTER* c, OBJECT* o)
{
    if (!IsFallenAngel(c->MonsterIndex) || o->Alpha < 0.01f)
    {
        return;
    }

    ShineArmour(o);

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
    // White wings: as bright as the terrain light, without its colour (torches would make them orange).
    const float wingLight = (terrainLight[0] + terrainLight[1] + terrainLight[2]) / 3.f * WING_LIGHT_FACTOR;
    Vector(wingLight, wingLight, wingLight, b->BodyLight);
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
    SwayWings(o, wingBones[WING_BONE]);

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
