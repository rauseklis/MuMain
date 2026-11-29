///////////////////////////////////////////////////////////////////////////////
// MonsterViewerScene.cpp - the monster viewer (MonsterViewer.exe)
///////////////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "MonsterViewerScene.h"

#include <algorithm>
#include <cwchar>
#include <filesystem>
#include <string>
#include <vector>

#include "App/Platform/Windows/Winmain.h"
#include "Camera/CameraProjection.h"
#include "Camera/CameraUtility.h"
#include "CharacterScene.h"
#include "Core/Input/KeyState.h"
#include "Engine/AI/GOBoid.h"
#include "Engine/Object/FallenAngels.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInfomation.h"
#include "Engine/Object/ZzzInterface.h"
#include "Engine/Object/ZzzObject.h"
#include "Engine/Object/ZzzOpenData.h"
#include "GameLogic/Pets/w_PetProcess.h"
#include "Render/Effects/ZzzEffect.h"
#include "Render/Renderer/MuRenderer.h"
#include "Render/Terrain/ZzzLodTerrain.h"
#include "Render/Textures/ZzzOpenglUtil.h"
#include "SceneCommon.h"
#include "SceneCore.h"
#include "SceneManager.h"
#include "UI/NewUI/NewUISystem.h"
#include "UI/Scaling/UITransform.h"
#include "World/MapInfra/MapManager.h"

extern bool Destroy;
extern int MouseX;
extern int MouseY;
extern vec3_t MouseTarget;

namespace Scenes::MonsterViewer
{
namespace
{
// The stage: the place of the middle character of the character selection (flat ground).
constexpr float STAGE_X = 8046.f;
constexpr float STAGE_Y = 19400.f;

// The camera keeps the direction of the character selection's camera but looks at the middle of the monster from
// this far away; W and S change it.
constexpr float LOOK_AT_HEIGHT = 200.f; // above the ground
constexpr float DEFAULT_CAMERA_DISTANCE = 800.f;
constexpr float NEAREST_CAMERA_DISTANCE = 200.f;
constexpr float FARTHEST_CAMERA_DISTANCE = 2500.f;
constexpr float CAMERA_DISTANCE_STEP = 8.f;

constexpr float FACING_CAMERA = 75.f; // the direction the characters on the stage face, in degrees
constexpr float TURN_STEP = 2.f;      // degrees per frame while A or D is held
constexpr float FULL_TURN = 360.f;

constexpr int MONSTER_KEY = 1;
constexpr int FIRST_MONSTER = 1114; // the Fallen Knight
constexpr int LAST_FALLEN_ANGEL = 1118;
constexpr int JUMP_STEP = 10; // monsters skipped by Page Up / Page Down

enum class Action
{
    Stand,
    Walk,
    Attack,
    Hit,
    Die,
    Count,
};

constexpr const wchar_t* ACTION_NAMES[] = {L"Stāv", L"Iet", L"Sit", L"Saņem sitienu", L"Mirst"};

// How often an action starts again, in milliseconds (0: it keeps going by itself).
constexpr double ACTION_REPEAT_MS[] = {0., 0., 2500., 1500., 4000.};

struct Shot
{
    int monster;
    Action action;
    float facing;
    double waitMs; // from the start of the action to the picture
    const wchar_t* label;
};

constexpr double SETTLE_MS = 1500.;
constexpr double SWING_MS = 350.;
constexpr double LATE_SWING_MS = 700.;
constexpr double DEATH_MS = 600.;
constexpr float SIDE_VIEW = FACING_CAMERA + 90.f;
constexpr int SHOT_QUALITY = 92;

constexpr const wchar_t* DATA_FOLDER = L"Data";
constexpr const wchar_t* DEFAULT_GAME_FOLDER = L"C:\\OpenMU Live Client";

constexpr int TEXT_LEFT = 10;
constexpr int TEXT_TOP = 10;
constexpr int TEXT_LINE = 14;

struct State
{
    bool enabled = false;
    bool loaded = false;
    std::vector<int> monsters;
    size_t current = 0;
    Action action = Action::Stand;
    double actionStart = 0.;
    float facing = FACING_CAMERA;
    float cameraDistance = DEFAULT_CAMERA_DISTANCE;
    int startMonster = FIRST_MONSTER;
    bool startMonsterGiven = false;

    std::wstring shotFolder;
    std::vector<Shot> shots;
    size_t shot = 0;
    bool shotStarted = false;
    bool shotRequested = false;
    bool shotSaved = false;
};

State g_viewer;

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

void AddShotsOf(int monster, std::vector<Shot>& shots)
{
    shots.push_back({monster, Action::Stand, FACING_CAMERA, SETTLE_MS, L"stav"});
    shots.push_back({monster, Action::Stand, SIDE_VIEW, SETTLE_MS, L"sanis"});
    shots.push_back({monster, Action::Attack, FACING_CAMERA, SWING_MS, L"sit1"});
    shots.push_back({monster, Action::Attack, FACING_CAMERA, LATE_SWING_MS, L"sit2"});
    shots.push_back({monster, Action::Die, FACING_CAMERA, DEATH_MS, L"mirst"});
}

// The pictures of the monster asked for with --monster, or else of all the fallen angels.
std::vector<Shot> BuildShots()
{
    std::vector<Shot> shots;
    if (g_viewer.startMonsterGiven)
    {
        AddShotsOf(g_viewer.startMonster, shots);
        return shots;
    }

    for (int monster = FIRST_MONSTER; monster <= LAST_FALLEN_ANGEL; ++monster)
    {
        AddShotsOf(monster, shots);
    }
    return shots;
}

// The viewer reads the monsters (the Data folder) of a game folder: its own folder when it sits in one, else the
// one given with --game, else the usual place of the game.
bool UseGameFolder(const wchar_t* commandLine)
{
    std::error_code error;
    if (std::filesystem::is_directory(DATA_FOLDER, error))
    {
        return true;
    }

    std::wstring folder = OptionValue(commandLine, L"--game");
    if (folder.empty())
    {
        folder = DEFAULT_GAME_FOLDER;
    }

    if (!std::filesystem::is_directory(std::filesystem::path(folder) / DATA_FOLDER, error))
    {
        const std::wstring message = L"Neatradu spēles mapi ar Data: " + folder +
                                     L"\nPalaid ar --game \"<spēles mape>\" vai ieliec skatītāju spēles mapē.";
        MessageBoxW(nullptr, message.c_str(), L"Emberion Monster Viewer", MB_OK | MB_ICONERROR);
        return false;
    }

    std::filesystem::current_path(folder, error);
    return !error;
}

// Every monster the client has a name for, in number order, and the fallen angels even without one.
std::vector<int> BuildMonsterList()
{
    std::vector<int> monsters;
    for (const MONSTER_SCRIPT& script : MonsterScript)
    {
        if (script.Name[0] != L'\0')
        {
            monsters.push_back(script.Type);
        }
    }

    for (int monster = FIRST_MONSTER; monster <= LAST_FALLEN_ANGEL; ++monster)
    {
        monsters.push_back(monster);
    }

    std::sort(monsters.begin(), monsters.end());
    monsters.erase(std::unique(monsters.begin(), monsters.end()), monsters.end());
    return monsters;
}

size_t IndexOf(int monster)
{
    const auto found = std::lower_bound(g_viewer.monsters.begin(), g_viewer.monsters.end(), monster);
    if (found == g_viewer.monsters.end())
    {
        return 0;
    }
    return static_cast<size_t>(found - g_viewer.monsters.begin());
}

int CurrentMonster()
{
    return g_viewer.monsters[g_viewer.current];
}

CHARACTER* FindShownMonster()
{
    for (int i = 0; i < MAX_CHARACTERS_CLIENT; ++i)
    {
        CHARACTER* c = &CharactersClient[i];
        if (c->Object.Live && c->Key == MONSTER_KEY)
        {
            return c;
        }
    }
    return nullptr;
}

void StandPosition(float& x, float& y)
{
    x = STAGE_X;
    y = STAGE_Y;
}

void SpawnMonster()
{
    DeleteCharacter(MONSTER_KEY);

    float x = 0.f;
    float y = 0.f;
    StandPosition(x, y);
    const int tileX = static_cast<int>(x / TERRAIN_SCALE);
    const int tileY = static_cast<int>(y / TERRAIN_SCALE);
    CHARACTER* c = CreateMonster(static_cast<EMonsterType>(CurrentMonster()), tileX, tileY, MONSTER_KEY);
    if (c != nullptr)
    {
        c->Object.Position[2] = RequestTerrainHeight(x, y);
    }
}

void StartAction(CHARACTER* c)
{
    g_viewer.actionStart = WorldTime;
    switch (g_viewer.action)
    {
    case Action::Stand:
        SetPlayerStop(c);
        break;
    case Action::Walk:
        SetPlayerWalk(c);
        break;
    case Action::Attack:
        SetPlayerAttack(c);
        break;
    case Action::Hit:
        SetPlayerShock(c, 1);
        break;
    case Action::Die:
        SetPlayerDie(c);
        c->Dead = 1;
        c->Movement = false;
        break;
    default:
        break;
    }
}

// A fresh monster for every new start, so a dead one stands up again and nothing of the last action stays.
void RestartAction()
{
    SpawnMonster();
    CHARACTER* c = FindShownMonster();
    if (c != nullptr)
    {
        StartAction(c);
    }
}

void ShowMonster(size_t index)
{
    g_viewer.current = index;
    RestartAction();
}

void ShowAction(Action action)
{
    g_viewer.action = action;
    RestartAction();
}

void RepeatActionWhenDue()
{
    const double repeat = ACTION_REPEAT_MS[static_cast<int>(g_viewer.action)];
    if (repeat <= 0. || WorldTime - g_viewer.actionStart < repeat)
    {
        return;
    }
    RestartAction();
}

void StepMonster(int step)
{
    const int count = static_cast<int>(g_viewer.monsters.size());
    const int next = (static_cast<int>(g_viewer.current) + step % count + count) % count;
    ShowMonster(static_cast<size_t>(next));
}

void StepAction(int step)
{
    const int count = static_cast<int>(Action::Count);
    const int next = (static_cast<int>(g_viewer.action) + step + count) % count;
    ShowAction(static_cast<Action>(next));
}

void HandleKeys()
{
    if (PressKey(VK_ESCAPE))
    {
        Destroy = true;
        return;
    }

    if (PressKey(VK_RIGHT))
        StepMonster(1);
    if (PressKey(VK_LEFT))
        StepMonster(-1);
    if (PressKey(VK_NEXT))
        StepMonster(JUMP_STEP);
    if (PressKey(VK_PRIOR))
        StepMonster(-JUMP_STEP);
    if (PressKey(VK_HOME))
        ShowMonster(IndexOf(FIRST_MONSTER));
    if (PressKey(VK_DOWN))
        StepAction(1);
    if (PressKey(VK_UP))
        StepAction(-1);
    if (PressKey(VK_SPACE))
        RestartAction();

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

// Keeps the monster where the viewer wants it: the game would only move it on orders from the server.
void PlaceMonster()
{
    CHARACTER* c = FindShownMonster();
    if (c == nullptr)
    {
        return;
    }

    OBJECT* o = &c->Object;
    StandPosition(o->Position[0], o->Position[1]);
    o->Angle[2] = g_viewer.facing;
    c->Movement = false;

    // The fallen angels lift and lower themselves; every other monster stands on the ground.
    if (!IsFallenAngel(c->MonsterIndex))
    {
        o->Position[2] = RequestTerrainHeight(o->Position[0], o->Position[1]);
    }
}

void MoveWorld()
{
    InitTerrainLight();
    MoveObjects();
    MoveMounts();
    MoveCharactersClient();
    MoveEffects();
    MoveJoints();
    MoveParticles();
    MoveBoids();
    ThePetProcess().UpdatePets();
}

void LoadStage()
{
    EnableMainRender = true;
    MouseOnWindow = false;

    gMapManager.WorldActive = WD_74NEW_CHARACTER_SCENE;
    gMapManager.LoadWorld(gMapManager.WorldActive);
    OpenCharacterSceneData();

    // No player of ours is in this world: the monster must not be taken for one.
    Hero = &CharactersClient[MAX_CHARACTERS_CLIENT];

    g_viewer.monsters = BuildMonsterList();
    g_viewer.loaded = true;
    if (!g_viewer.shotFolder.empty())
    {
        g_viewer.shots = BuildShots();
        return;
    }
    ShowMonster(IndexOf(g_viewer.startMonster));
}

void OnShotSaved(const ScreenshotOutcome& /*outcome*/)
{
    g_viewer.shotSaved = true;
}

std::wstring ShotPath(const Shot& shot)
{
    wchar_t name[64];
    swprintf_s(name, L"\\%02zu_%d_%ls.jpg", g_viewer.shot + 1, shot.monster, shot.label);
    return g_viewer.shotFolder + name;
}

// The picture mode (--shots): every shot shows its monster and action, waits, captures and goes on; then the
// program quits.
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
        g_viewer.current = IndexOf(shot.monster);
        g_viewer.facing = shot.facing;
        ShowAction(shot.action);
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
    const float level = -sinf(pitch); // the share of the look that stays level
    direction[0] = level * sinf(yaw);
    direction[1] = level * cosf(yaw);
    direction[2] = -cosf(pitch);
}

// The camera of the character selection sets itself anew every frame; the viewer then moves it in front of the
// monster, keeping its direction.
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

    BeginBitmap();
    g_pRenderText->SetFont(g_hFont);
    g_pRenderText->SetTextColor(255, 255, 255, 255);
    g_pRenderText->SetBgColor(0, 0, 0, 160);

    wchar_t text[160];
    const int monster = CurrentMonster();
    swprintf_s(text, L"Monstrs %d: %ls", monster, getMonsterName(monster));
    RenderTextLine(0, text);
    swprintf_s(text, L"Darbība: %ls", ACTION_NAMES[static_cast<int>(g_viewer.action)]);
    RenderTextLine(1, text);

    if (g_viewer.shotFolder.empty())
    {
        RenderTextLine(3,
                       L"Bultas pa kreisi / pa labi: cits monstrs (Page Up / Page Down: 10 uz priekšu, Home: Fallen)");
        RenderTextLine(4, L"Bultas augšā / lejā: cita darbība, atstarpe: vēlreiz");
        RenderTextLine(5, L"A / D: griezt, W / S: tuvāk / tālāk, Print Screen: bilde, Esc: iziet");
    }
    EndBitmap();
}
} // namespace

bool Enable(const wchar_t* commandLine)
{
    g_viewer.enabled = true;
    g_viewer.shotFolder = OptionValue(commandLine, L"--shots");

    const std::wstring monster = OptionValue(commandLine, L"--monster");
    if (!monster.empty())
    {
        g_viewer.startMonster = _wtoi(monster.c_str());
        g_viewer.startMonsterGiven = true;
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
        RepeatActionWhenDue();
    }
    else
    {
        TakeShots();
    }

    PlaceMonster();
    MoveWorld();
}

bool Render()
{
    if (!g_viewer.loaded || g_viewer.monsters.empty())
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
} // namespace Scenes::MonsterViewer
