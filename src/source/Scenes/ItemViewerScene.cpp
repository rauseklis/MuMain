///////////////////////////////////////////////////////////////////////////////
// ItemViewerScene.cpp - the item viewer (ItemViewer.exe)
///////////////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "ItemViewerScene.h"

#include <algorithm>
#include <cwchar>
#include <filesystem>
#include <string>
#include <vector>

#include "App/Platform/Windows/Winmain.h"
#include "Camera/CameraProjection.h"
#include "Camera/CameraUtility.h"
#include "CharacterScene.h"
#include "Character/CharacterManager.h"
#include "Core/Input/KeyState.h"
#include "Data/DataHandler/ItemData/ItemDataHandler.h"
#include "Data/DataHandler/ItemData/ItemModelLoader.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInfomation.h"
#include "Engine/Object/ZzzInterface.h"
#include "Engine/Object/ZzzInventory.h"
#include "Engine/Object/ZzzObject.h"
#include "Engine/Object/ZzzOpenData.h"
#include "GameLogic/Social/MonkSystem.h"
#include "Render/Effects/ZzzEffect.h"
#include "Render/Renderer/MuRenderer.h"
#include "Render/Terrain/ZzzLodTerrain.h"
#include "Render/Textures/ZzzOpenglUtil.h"
#include "SceneCommon.h"
#include "SceneCore.h"
#include "SceneManager.h"
#include "UI/Legacy/UIControls.h"
#include "UI/NewUI/NewUISystem.h"
#include "UI/Scaling/UITransform.h"
#include "World/MapInfra/MapManager.h"

extern bool Destroy;
extern int MouseX;
extern int MouseY;
extern vec3_t MouseTarget;
extern ITEM_ATTRIBUTE* ItemAttribute;

namespace Scenes::ItemViewer
{
namespace
{
// The stage: the place of the middle character of the character selection (flat ground).
constexpr float STAGE_X = 8046.f;
constexpr float STAGE_Y = 19400.f;

// The camera keeps the direction of the character selection's camera but looks at the middle of the mannequin from
// this far away; W and S change it.
constexpr float LOOK_AT_HEIGHT = 130.f; // above the ground
constexpr float DEFAULT_CAMERA_DISTANCE = 450.f;
constexpr float NEAREST_CAMERA_DISTANCE = 120.f;
constexpr float FARTHEST_CAMERA_DISTANCE = 1500.f;
constexpr float CAMERA_DISTANCE_STEP = 8.f;

constexpr float FACING_CAMERA = 75.f; // the direction the mannequin faces, in degrees
constexpr float TURN_STEP = 2.f;      // degrees per frame while A or D is held
constexpr float FULL_TURN = 360.f;

constexpr int MANNEQUIN_KEY = 1;
constexpr int LAST_GROUP_SHOWN = 12;              // weapons (0-5), shields (6), armour parts (7-11), wings (12)
constexpr int NUMBERS_PER_GROUP = MAX_ITEM_INDEX; // 512
constexpr int MAX_ITEM_LEVEL = 15;
constexpr int JUMP_STEP = 10; // items skipped by Page Up / Page Down
constexpr int CLAWS_GROUP = 0;
constexpr int CLAWS_NUMBER = 56; // Divine Claws of the Archangel, the item this tool was first made for

// The player bodies that can wear the items, Rage Fighter first (it wears the claws).
constexpr CLASS_TYPE CLASSES[] = {CLASS_RAGEFIGHTER, CLASS_KNIGHT,    CLASS_WIZARD,  CLASS_ELF,
                                  CLASS_DARK,        CLASS_DARK_LORD, CLASS_SUMMONER};
constexpr const wchar_t* CLASS_NAMES[] = {L"Rage Fighter",    L"Dark Knight", L"Dark Wizard", L"Fairy Elf",
                                          L"Magic Gladiator", L"Dark Lord",   L"Summoner"};
constexpr int CLASS_COUNT = static_cast<int>(sizeof(CLASSES) / sizeof(CLASSES[0]));

enum class Action
{
    Stand,
    Attack,
    Count,
};

// How often the attack starts again, in milliseconds.
constexpr double ATTACK_REPEAT_MS = 2000.;

constexpr const wchar_t* GAME_DATA_MARK = L"Data\\Player"; // every game folder has it
constexpr const wchar_t* DEFAULT_GAME_FOLDER = L"C:\\OpenMU Live Client";

constexpr int TEXT_LEFT = 10;
constexpr int TEXT_TOP = 10;
constexpr int TEXT_LINE = 14;

// The inventory icon, drawn in reference-viewport coordinates (REFERENCE_WIDTH x REFERENCE_HEIGHT).
constexpr float ICON_X = 520.f;
constexpr float ICON_Y = 70.f;
constexpr float ICON_W = 100.f;
constexpr float ICON_H = 100.f;

struct ItemId
{
    int group;
    int number;
};

struct Shot
{
    Action action;
    float facing;
    double waitMs;
    const wchar_t* label;
};

constexpr double SETTLE_MS = 1200.;
constexpr double SWING_MS = 350.;
constexpr float SIDE_VIEW = FACING_CAMERA + 90.f;
constexpr int SHOT_QUALITY = 92;

struct State
{
    bool enabled = false;
    bool loaded = false;
    std::vector<ItemId> items;
    size_t current = 0;
    int level = 0;
    bool excellent = false;
    bool townMode = false; // show the item as it looks in a safe zone / town
    int classIndex = 0;
    Action action = Action::Stand;
    double actionStart = 0.;
    float facing = FACING_CAMERA;
    float cameraDistance = DEFAULT_CAMERA_DISTANCE;

    ItemId startItem = {CLAWS_GROUP, CLAWS_NUMBER};
    bool startItemGiven = false;
    int startClass = -1;

    std::wstring shotFolder;
    std::vector<Shot> shots;
    size_t shot = 0;
    bool shotStarted = false;
    bool shotRequested = false;
    bool shotSaved = false;
};

State g_viewer;

int ItemIndex(const ItemId& id)
{
    return id.group * NUMBERS_PER_GROUP + id.number;
}

std::wstring OptionValue(const wchar_t* commandLine, const wchar_t* option)
{
    const wchar_t* found = commandLine != nullptr ? std::wcsstr(commandLine, option) : nullptr;
    if (found == nullptr)
    {
        return {};
    }

    const wchar_t* value = found + std::wcslen(option);
    while (*value == L' ')
    {
        ++value;
    }

    const wchar_t end = *value == L'"' ? L'"' : L' ';
    if (end == L'"')
    {
        ++value;
    }

    const wchar_t* last = value;
    while (*last != L'\0' && *last != end)
    {
        ++last;
    }
    return std::wstring(value, last);
}

// The viewer reads the data (the Data folder) of a game folder: its own folder when it sits in one, else the one
// given with --game, else the usual place of the game.
bool UseGameFolder(const wchar_t* commandLine)
{
    std::error_code error;
    if (std::filesystem::is_directory(GAME_DATA_MARK, error))
    {
        return true;
    }

    std::wstring folder = OptionValue(commandLine, L"--game");
    if (folder.empty())
    {
        folder = DEFAULT_GAME_FOLDER;
    }

    if (!std::filesystem::is_directory(std::filesystem::path(folder) / GAME_DATA_MARK, error))
    {
        const std::wstring message = L"Neatradu spēles mapi ar Data: " + folder +
                                     L"\nPalaid ar --game \"<spēles mape>\" vai ieliec skatītāju spēles mapē.";
        MessageBoxW(nullptr, message.c_str(), L"Emberion Item Viewer", MB_OK | MB_ICONERROR);
        return false;
    }

    std::filesystem::current_path(folder, error);
    return !error;
}

const wchar_t* ItemName(const ItemId& id)
{
    ITEM_ATTRIBUTE* attribute = g_ItemDataHandler.GetItemAttribute(ItemIndex(id));
    if (attribute != nullptr && attribute->Name[0] != L'\0')
    {
        return attribute->Name;
    }
    return L"?";
}

// Every item the client has a name for, in the groups a mannequin can wear (weapons, armour, wings), in order.
std::vector<ItemId> BuildItemList()
{
    std::vector<ItemId> items;
    for (int group = 0; group <= LAST_GROUP_SHOWN; ++group)
    {
        for (int number = 0; number < NUMBERS_PER_GROUP; ++number)
        {
            const ItemId id = {group, number};
            ITEM_ATTRIBUTE* attribute = g_ItemDataHandler.GetItemAttribute(ItemIndex(id));
            if (attribute != nullptr && attribute->Name[0] != L'\0')
            {
                items.push_back(id);
            }
        }
    }
    return items;
}

size_t IndexOf(const ItemId& id)
{
    for (size_t i = 0; i < g_viewer.items.size(); ++i)
    {
        if (g_viewer.items[i].group == id.group && g_viewer.items[i].number == id.number)
        {
            return i;
        }
    }
    return 0;
}

const ItemId& CurrentItem()
{
    return g_viewer.items[g_viewer.current];
}

CHARACTER* FindMannequin()
{
    for (int i = 0; i < MAX_CHARACTERS_CLIENT; ++i)
    {
        CHARACTER* c = &CharactersClient[i];
        if (c->Object.Live && c->Key == MANNEQUIN_KEY)
        {
            return c;
        }
    }
    return nullptr;
}

void SetSlot(PART_t* slot, short type)
{
    slot->Type = type;
    slot->Level = static_cast<BYTE>(g_viewer.level);
    slot->ExcellentFlags = g_viewer.excellent ? 0x3F : 0;
    slot->AncientDiscriminator = 0;
}

// Puts the current item into the slot its group belongs to, so RenderCharacter draws it.
void EquipMannequin(CHARACTER* c)
{
    const ItemId& id = CurrentItem();
    const short type = static_cast<short>(MODEL_ITEM + ItemIndex(id));

    // Rage Fighter glove weapons (e.g. the Divine Claws) are two sub-models, one per hand.
    if (g_CMonkSystem.IsSwordformGloves(type))
    {
        SetSlot(&c->Weapon[0], type);
        SetSlot(&c->Weapon[1], type);
        return;
    }

    PART_t* slot = &c->Weapon[0];
    if (id.group == 6)
    {
        slot = &c->Weapon[1]; // shield
    }
    else if (id.group >= 7 && id.group <= 11)
    {
        slot = &c->BodyPart[id.group - 6]; // helm(1) armor(2) pants(3) gloves(4) boots(5)
    }
    else if (id.group == 12)
    {
        slot = &c->Wing;
    }
    SetSlot(slot, type);
}

void StartAction(CHARACTER* c)
{
    g_viewer.actionStart = WorldTime;
    if (g_viewer.action == Action::Attack)
    {
        SetPlayerAttack(c);
    }
    else
    {
        SetPlayerStop(c);
    }
}

// A fresh mannequin for every change, so nothing of the last item, level or class stays.
void SpawnMannequin()
{
    DeleteCharacter(MANNEQUIN_KEY);

    const int tileX = static_cast<int>(STAGE_X / TERRAIN_SCALE);
    const int tileY = static_cast<int>(STAGE_Y / TERRAIN_SCALE);
    CHARACTER* c = CreateCharacter(MANNEQUIN_KEY, MODEL_PLAYER, static_cast<unsigned char>(tileX),
                                   static_cast<unsigned char>(tileY), FACING_CAMERA);
    if (c == nullptr)
    {
        return;
    }

    c->Class = CLASSES[g_viewer.classIndex];
    c->SkinIndex = gCharacterManager.GetSkinModelIndex(c->Class);
    EquipMannequin(c);
    SetChangeClass(c); // refreshes the body meshes and the per-class scale
    c->Object.Position[0] = STAGE_X;
    c->Object.Position[1] = STAGE_Y;
    c->Object.Position[2] = RequestTerrainHeight(STAGE_X, STAGE_Y);
    StartAction(c);
}

void ShowCurrent()
{
    SpawnMannequin();
}

void StepItem(int step)
{
    const int count = static_cast<int>(g_viewer.items.size());
    if (count == 0)
    {
        return;
    }
    const int next = ((static_cast<int>(g_viewer.current) + step) % count + count) % count;
    g_viewer.current = static_cast<size_t>(next);
    ShowCurrent();
}

void StepLevel(int step)
{
    g_viewer.level = std::clamp(g_viewer.level + step, 0, MAX_ITEM_LEVEL);
    ShowCurrent();
}

void StepClass(int step)
{
    g_viewer.classIndex = (g_viewer.classIndex + step + CLASS_COUNT) % CLASS_COUNT;
    ShowCurrent();
}

void ToggleExcellent()
{
    g_viewer.excellent = !g_viewer.excellent;
    ShowCurrent();
}

void ToggleAction()
{
    g_viewer.action = g_viewer.action == Action::Stand ? Action::Attack : Action::Stand;
    ShowCurrent();
}

void RepeatAttackWhenDue()
{
    if (g_viewer.action != Action::Attack || WorldTime - g_viewer.actionStart < ATTACK_REPEAT_MS)
    {
        return;
    }
    ShowCurrent();
}

void HandleKeys()
{
    if (PressKey(VK_ESCAPE))
    {
        Destroy = true;
        return;
    }

    if (PressKey(VK_RIGHT))
        StepItem(1);
    if (PressKey(VK_LEFT))
        StepItem(-1);
    if (PressKey(VK_NEXT))
        StepItem(JUMP_STEP);
    if (PressKey(VK_PRIOR))
        StepItem(-JUMP_STEP);
    if (PressKey(VK_HOME))
    {
        g_viewer.current = IndexOf({CLAWS_GROUP, CLAWS_NUMBER});
        ShowCurrent();
    }
    if (PressKey(VK_UP))
        StepLevel(1);
    if (PressKey(VK_DOWN))
        StepLevel(-1);
    if (PressKey('E'))
        ToggleExcellent();
    if (PressKey('C'))
        StepClass(1);
    if (PressKey('T'))
    {
        g_viewer.townMode = !g_viewer.townMode;
    }
    if (PressKey(VK_SPACE))
        ToggleAction();

    const float turn = TURN_STEP * FPS_ANIMATION_FACTOR;
    if (Core::Input::IsKeyDown('A'))
        g_viewer.facing = std::fmod(g_viewer.facing + turn, FULL_TURN);
    if (Core::Input::IsKeyDown('D'))
        g_viewer.facing = std::fmod(g_viewer.facing - turn + FULL_TURN, FULL_TURN);

    const float zoom = CAMERA_DISTANCE_STEP * FPS_ANIMATION_FACTOR;
    if (Core::Input::IsKeyDown('W'))
        g_viewer.cameraDistance = std::max(NEAREST_CAMERA_DISTANCE, g_viewer.cameraDistance - zoom);
    if (Core::Input::IsKeyDown('S'))
        g_viewer.cameraDistance = std::min(FARTHEST_CAMERA_DISTANCE, g_viewer.cameraDistance + zoom);
}

// Keeps the mannequin where the viewer wants it: the game would only move it on orders from the server.
void PlaceMannequin()
{
    CHARACTER* c = FindMannequin();
    if (c == nullptr)
    {
        return;
    }

    OBJECT* o = &c->Object;
    o->Position[0] = STAGE_X;
    o->Position[1] = STAGE_Y;
    o->Position[2] = RequestTerrainHeight(STAGE_X, STAGE_Y);
    o->Angle[2] = g_viewer.facing;
    c->Movement = false;
    c->Dead = 0;
    c->SafeZone = g_viewer.townMode;
}

void MoveWorld()
{
    InitTerrainLight();
    MoveObjects();
    MoveCharactersClient();
    MoveEffects();
    MoveJoints();
    MoveParticles();
}

void LoadStage()
{
    EnableMainRender = true;
    MouseOnWindow = false;

    gMapManager.WorldActive = WD_74NEW_CHARACTER_SCENE;
    gMapManager.LoadWorld(gMapManager.WorldActive);
    OpenCharacterSceneData();

    // Load every item model and its textures up front, so each item shows at once.
    Data::Items::ModelLoader::OpenModels();
    Data::Items::ModelLoader::OpenTextures();

    // No player of ours is in this world: the mannequin must not be taken for the hero.
    Hero = &CharactersClient[MAX_CHARACTERS_CLIENT];

    g_viewer.items = BuildItemList();
    if (g_viewer.startClass >= 0 && g_viewer.startClass < CLASS_COUNT)
    {
        g_viewer.classIndex = g_viewer.startClass;
    }
    g_viewer.loaded = true;

    if (!g_viewer.shotFolder.empty())
    {
        g_viewer.shots = {{Action::Stand, FACING_CAMERA, SETTLE_MS, L"priekša"},
                          {Action::Stand, SIDE_VIEW, SETTLE_MS, L"sanis"},
                          {Action::Attack, FACING_CAMERA, SWING_MS, L"sit"}};
        g_viewer.current = IndexOf(g_viewer.startItem);
        return;
    }

    g_viewer.current = IndexOf(g_viewer.startItem);
    ShowCurrent();
}

void OnShotSaved(const ScreenshotOutcome& /*outcome*/)
{
    g_viewer.shotSaved = true;
}

std::wstring ShotPath(const Shot& shot)
{
    const ItemId& id = CurrentItem();
    wchar_t name[96];
    swprintf_s(name, L"\\%02zu_%d_%d_%ls.jpg", g_viewer.shot + 1, id.group, id.number, shot.label);
    return g_viewer.shotFolder + name;
}

// The picture mode (--shots): every shot shows the item in an action, waits, captures and goes on; then quits.
void TakeShots()
{
    if (g_viewer.shot >= g_viewer.shots.size())
    {
        Destroy = true;
        return;
    }

    const Shot& shot = g_viewer.shots[g_viewer.shot];
    if (!g_viewer.shotStarted)
    {
        g_viewer.shotStarted = true;
        g_viewer.facing = shot.facing;
        g_viewer.action = shot.action;
        ShowCurrent();
        return;
    }

    if (!g_viewer.shotRequested)
    {
        if (WorldTime - g_viewer.actionStart >= shot.waitMs)
        {
            g_viewer.shotRequested = RequestScriptedScreenshot(ShotPath(shot), SHOT_QUALITY, OnShotSaved);
        }
        return;
    }

    if (g_viewer.shotSaved)
    {
        ++g_viewer.shot;
        g_viewer.shotStarted = false;
        g_viewer.shotRequested = false;
        g_viewer.shotSaved = false;
    }
}

// The direction the camera looks in, from its angles as BeginOpengl turns the world (pitch about x, then yaw about
// z): the eye looks along -z before the turns.
void ViewDirection(vec3_t direction)
{
    const float pitch = g_Camera.Angle[0] * Q_PI / 180.f;
    const float yaw = g_Camera.Angle[2] * Q_PI / 180.f;
    const float level = -sinf(pitch);
    direction[0] = level * sinf(yaw);
    direction[1] = level * cosf(yaw);
    direction[2] = -cosf(pitch);
}

void PlaceCamera()
{
    MoveMainCamera();

    vec3_t target = {STAGE_X, STAGE_Y, RequestTerrainHeight(STAGE_X, STAGE_Y) + LOOK_AT_HEIGHT};
    vec3_t direction;
    ViewDirection(direction);
    VectorMA(target, -g_viewer.cameraDistance, direction, g_Camera.Position);
}

void SetupView()
{
    PlaceCamera();

    const auto viewport = UI::Scaling::FullReferenceViewport();
    mu::GetRenderer().SetClearColor(0.f, 0.f, 0.f, 1.f);
    BeginOpengl(viewport.x, viewport.y, viewport.width, viewport.height);

    vec3_t cameraPosition;
    VectorCopy(g_Camera.Position, cameraPosition);
    CreateFrustrum(static_cast<float>(viewport.width) / static_cast<float>(REFERENCE_WIDTH),
                   static_cast<float>(viewport.height) / static_cast<float>(REFERENCE_HEIGHT), cameraPosition);
    CameraProjection::ScreenToWorldRay(g_Camera, MouseX, MouseY, MouseTarget);
}

void RenderTextLine(int line, const wchar_t* text)
{
    g_pRenderText->RenderText(TEXT_LEFT, TEXT_TOP + line * TEXT_LINE, text);
}

void RenderOverlay()
{
    BeginSprite();
    RenderSprites();
    RenderParticles();
    RenderPoints();
    EndSprite();

    // The inventory icon of the current item (the bag view), with its glow and excellent shine.
    const ItemId& id = CurrentItem();
    RenderItem3D(ICON_X, ICON_Y, ICON_W, ICON_H, ItemIndex(id), g_viewer.level, g_viewer.excellent ? 0x3F : 0, 0, true);

    BeginBitmap();
    g_pRenderText->SetFont(g_hFont);
    g_pRenderText->SetTextColor(255, 255, 255, 255);
    g_pRenderText->SetBgColor(0, 0, 0, 160);

    wchar_t text[200];
    swprintf_s(text, L"Grupa %d Nr %d (idx %d): %ls", id.group, id.number, ItemIndex(id), ItemName(id));
    RenderTextLine(0, text);
    swprintf_s(text, L"Līmenis +%d%ls | Klase: %ls%ls", g_viewer.level, g_viewer.excellent ? L" | Excellent" : L"",
               CLASS_NAMES[g_viewer.classIndex], g_viewer.townMode ? L" | Pilsēta" : L"");
    RenderTextLine(1, text);

    if (g_viewer.shotFolder.empty())
    {
        RenderTextLine(3, L"Bultas pa kreisi / pa labi: cits items (Page Up / Page Down: 10, Home: Claws)");
        RenderTextLine(4, L"Bultas augšā / lejā: līmenis, E: excellent, C: cita klase, T: pilsēta, atstarpe: sist");
        RenderTextLine(5, L"A / D: griezt, W / S: tuvāk / tālāk, Print Screen: bilde, Esc: iziet");
    }
    EndBitmap();
}
} // namespace

bool Enable(const wchar_t* commandLine)
{
    g_viewer.enabled = true;
    g_viewer.shotFolder = OptionValue(commandLine, L"--shots");

    const std::wstring item = OptionValue(commandLine, L"--item");
    if (!item.empty())
    {
        const int index = _wtoi(item.c_str());
        g_viewer.startItem = {index / NUMBERS_PER_GROUP, index % NUMBERS_PER_GROUP};
        g_viewer.startItemGiven = true;
    }

    const std::wstring group = OptionValue(commandLine, L"--group");
    const std::wstring number = OptionValue(commandLine, L"--number");
    if (!group.empty() && !number.empty())
    {
        g_viewer.startItem = {_wtoi(group.c_str()), _wtoi(number.c_str())};
        g_viewer.startItemGiven = true;
    }

    const std::wstring cls = OptionValue(commandLine, L"--class");
    if (!cls.empty())
    {
        g_viewer.startClass = _wtoi(cls.c_str());
    }

    return UseGameFolder(commandLine);
}

bool IsEnabled()
{
    return g_viewer.enabled;
}

void Move()
{
    if (!g_viewer.loaded)
    {
        LoadStage();
    }

    if (g_viewer.shotFolder.empty())
    {
        HandleKeys();
        RepeatAttackWhenDue();
    }
    else
    {
        TakeShots();
    }

    PlaceMannequin();
    MoveWorld();
}

bool Render()
{
    if (!g_viewer.loaded || g_viewer.items.empty())
    {
        return false;
    }

    FogEnable = true;
    SetupView();
    RenderCharacterScene3D();
    RenderOverlay();
    EndOpengl();
    return true;
}
} // namespace Scenes::ItemViewer
