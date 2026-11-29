#include "stdafx.h"
#include "Engine/Object/BloodCastleAngels.h"
#include "Data/DataHandler/LoadData.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Render/Models/ZzzBMD.h"

#include <cstring>

namespace
{
struct AngelLook
{
    int monster;
    int modelSlot;  // the slot in Models[] the angel is drawn with
    int fileNumber; // BloodCastle01.bmd (Archangel) or BloodCastle02.bmd (Messenger)
    float scale;
};

// The slots sit at the end of the monster models (MAX_MODEL_MONSTER is 400, the last real monster model is 216), so
// the angels are handled like every other monster: walking, attacking, hurt and dying. The quest NPCs 232 and 233 keep
// their own slots and stay NPCs.
constexpr int ARCHANGEL_SLOT = MODEL_MONSTER01 + 380;
constexpr int MESSENGER_SLOT = MODEL_MONSTER01 + 381;

constexpr AngelLook ANGEL_LOOKS[] = {
    {MONSTER_BC_ANGEL_ARCHANGEL, ARCHANGEL_SLOT, 1, 1.0f},
    {MONSTER_BC_ANGEL_MESSENGER, MESSENGER_SLOT, 2, 1.0f},
};

// Idle, idle 2, walk, attack 1 and 2, hit, die, appear, attack 3 and 4, run, attack 5: what a monster model has.
constexpr int MONSTER_ACTION_COUNT = MONSTER01_ATTACK5 + 1;

// Keys of the idle animation, the only action of both models.
constexpr int IDLE_KEYS = 12;

const AngelLook* FindLook(int monster)
{
    for (const AngelLook& look : ANGEL_LOOKS)
    {
        if (look.monster == monster)
        {
            return &look;
        }
    }
    return nullptr;
}

// Copies the keys of one bone of the idle action into every new action.
void CopyBoneActions(Bone_t& bone, int oldCount, int newCount)
{
    if (bone.Dummy || bone.BoneMatrixes == nullptr)
    {
        return;
    }

    BoneMatrix_t* extended = new BoneMatrix_t[newCount]();
    const BoneMatrix_t& idle = bone.BoneMatrixes[0];
    for (int action = 0; action < newCount; ++action)
    {
        if (action < oldCount)
        {
            extended[action] = bone.BoneMatrixes[action];
            continue;
        }

        if (idle.Position == nullptr)
        {
            continue;
        }

        extended[action].Position = new vec3_t[IDLE_KEYS];
        extended[action].Rotation = new vec3_t[IDLE_KEYS];
        extended[action].Quaternion = new vec4_t[IDLE_KEYS];
        std::memcpy(extended[action].Position, idle.Position, sizeof(vec3_t) * IDLE_KEYS);
        std::memcpy(extended[action].Rotation, idle.Rotation, sizeof(vec3_t) * IDLE_KEYS);
        std::memcpy(extended[action].Quaternion, idle.Quaternion, sizeof(vec4_t) * IDLE_KEYS);
    }

    delete[] bone.BoneMatrixes;
    bone.BoneMatrixes = extended;
}

// The angel models have one action, the idle animation of 12 keys. Gives the model the actions of a monster, each a
// copy of the idle animation, so that walking, attacking, being hit and dying work like for any monster.
void GiveMonsterActions(BMD& model)
{
    const int oldCount = model.NumActions;
    if (oldCount != 1 || model.Actions == nullptr || model.Actions[0].NumAnimationKeys != IDLE_KEYS ||
        model.Actions[0].LockPositions)
    {
        return;
    }

    Action_t* extended = new Action_t[MONSTER_ACTION_COUNT]();
    for (int action = 0; action < MONSTER_ACTION_COUNT; ++action)
    {
        extended[action] = model.Actions[0];
        extended[action].Loop = false;
    }
    delete[] model.Actions;
    model.Actions = extended;

    for (int bone = 0; bone < model.NumBones; ++bone)
    {
        CopyBoneActions(model.Bones[bone], oldCount, MONSTER_ACTION_COUNT);
    }
    model.NumActions = static_cast<short>(MONSTER_ACTION_COUNT);

    model.Actions[MONSTER01_STOP1].PlaySpeed = 0.25f;
    model.Actions[MONSTER01_STOP2].PlaySpeed = 0.2f;
    model.Actions[MONSTER01_WALK].PlaySpeed = 0.34f;
    model.Actions[MONSTER01_ATTACK1].PlaySpeed = 0.5f;
    model.Actions[MONSTER01_ATTACK2].PlaySpeed = 0.5f;
    model.Actions[MONSTER01_ATTACK3].PlaySpeed = 0.5f;
    model.Actions[MONSTER01_ATTACK4].PlaySpeed = 0.5f;
    model.Actions[MONSTER01_ATTACK5].PlaySpeed = 0.5f;
    model.Actions[MONSTER01_SHOCK].PlaySpeed = 0.5f;
    model.Actions[MONSTER01_RUN].PlaySpeed = 0.4f;
    model.Actions[MONSTER01_APEAR].PlaySpeed = 0.25f;
    model.Actions[MONSTER01_DIE].PlaySpeed = 0.35f;
    model.Actions[MONSTER01_DIE].Loop = true;
}

void OpenAngelModel(const AngelLook& look)
{
    BMD& model = Models[look.modelSlot];
    if (model.NumActions >= MONSTER_ACTION_COUNT)
    {
        return;
    }

    if (model.NumMeshs == 0)
    {
        gLoadData.AccessModel(look.modelSlot, L"Data\\Npc\\", L"BloodCastle", look.fileNumber);
        gLoadData.OpenTexture(look.modelSlot, L"Npc\\");
    }
    GiveMonsterActions(model);
}
} // namespace

CHARACTER* CreateBloodCastleAngel(EMonsterType type, int key, int positionX, int positionY)
{
    const AngelLook* look = FindLook(static_cast<int>(type));
    if (look == nullptr)
    {
        return nullptr;
    }

    OpenAngelModel(*look);
    if (Models[look->modelSlot].NumActions < MONSTER_ACTION_COUNT)
    {
        return nullptr;
    }

    CHARACTER* c = CreateCharacter(key, look->modelSlot, static_cast<unsigned char>(positionX),
                                   static_cast<unsigned char>(positionY));
    c->Object.Scale = look->scale;
    return c;
}

bool IsBloodCastleAngel(int monsterIndex)
{
    return FindLook(monsterIndex) != nullptr;
}
