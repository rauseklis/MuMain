#include "UI/Scaling/ScaleCheck.h"

#include <SDL3/SDL.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "App/stdafx.h"
#include "Core/Platform/WinIni.h"
#include "Core/Text/Utf8.h"
#include "Core/Utilities/Log/MuLogger.h"
#include "Render/Renderer/FramePixelReadback.h"
#include "Render/Renderer/MuRenderer.h"
#include "Render/Textures/ZzzOpenglUtil.h"
#include "Render/Textures/ZzzTexture.h"
#include "Scenes/LoadingScene.h"
#include "Scenes/SceneCommon.h"
#include "Scenes/SceneCore.h"
#include "UI/Legacy/UIMng.h"
#include "UI/NewUI/NewUISystem.h"
#include "UI/NewUI/Options/ResolutionList.h"
#include "UI/Scaling/ScaleReport.h"
#include "UI/Scaling/UITransform.h"

extern unsigned int WindowWidth;
extern unsigned int WindowHeight;
extern BOOL g_bUseWindowMode;
extern bool FogEnable;
void MuApplyWindowResolution(unsigned int width, unsigned int height, bool windowed);
std::string MuDescribeWindowMetrics();
void MuPlaceVirtualMouse(float windowX, float windowY);

namespace UI::Scaling::ScaleCheck
{
namespace
{
constexpr const char* kSwitchArgument = "--scale-check";
constexpr const wchar_t* kConfigSection = L"UI";
constexpr const wchar_t* kConfigKey = L"ScaleCheck";
constexpr const char* kOutputFolder = "ScaleCheck";
constexpr const char* kReportFile = "scales.txt";
constexpr const char* kProgressFile = "progress.txt";
// A scene must have been up this many frames before it is captured, so its camera, fade-ins and the server list the
// login screen waits for have settled.
constexpr int kSceneSettleFrames = 240;
constexpr int kResizeSettleFrames = 30;
constexpr int kShotSettleFrames = 8;
constexpr int kMaxReadbackAttempts = 120;
constexpr int kMaxRequestAttempts = 600;
constexpr float kMouseXFraction = 0.5f;
constexpr float kMouseYFraction = 0.55f;
constexpr int kUnlimitedDesktop = 100000;
constexpr int kLoadingBitmapCount = 4;

enum class Group
{
    Login,
    Character,
    Game,
    Count,
};

constexpr const char* kGroupNames[] = {"login", "character", "game"};

using Step = std::function<bool()>;

struct Shot
{
    const char* name;
    void (*setup)();
    void (*teardown)();
};

struct CaptureState
{
    bool requested = false;
    bool done = false;
    int requestAttempts = 0;
    int readbackAttempts = 0;
    std::string name;
};

struct State
{
    bool active = false;
    bool groupDone[static_cast<int>(Group::Count)] = {};
    bool groupRunning = false;
    Group running = Group::Login;
    Group candidate = Group::Count;
    int candidateFrames = 0;
    std::deque<Step> steps;
    std::filesystem::path folder;
    unsigned int originalWidth = 0;
    unsigned int originalHeight = 0;
    bool originalWindowed = true;
    int requestedWidth = 0;
    int requestedHeight = 0;
    CaptureState capture;
    bool loadingOverride = false;
    std::unique_ptr<CLoadingScene> loading;
};

State g_state;

std::filesystem::path ExecutableFolder()
{
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    return std::filesystem::path(path).parent_path();
}

bool Requested()
{
    const std::wstring commandLine = GetCommandLineW();
    if (commandLine.find(L"--scale-check") != std::wstring::npos)
        return true;
    const std::wstring configPath = (ExecutableFolder() / L"config.ini").wstring();
    return GetPrivateProfileIntW(kConfigSection, kConfigKey, 0, configPath.c_str()) != 0;
}

void AppendLine(const char* file, const std::string& line)
{
    std::ofstream out(g_state.folder / file, std::ios::app);
    out << line << '\n';
}

void Note(const std::string& text)
{
    mu::log::Get("render")->info("[ScaleCheck] {}", text);
    AppendLine(kProgressFile, text);
}

// --- steps ------------------------------------------------------------------------------------------------------

Step Wait(int frames)
{
    return [frames]() mutable { return --frames <= 0; };
}

Step Do(std::function<void()> action)
{
    return [action = std::move(action)]()
    {
        action();
        return true;
    };
}

void ResizeTo(int width, int height)
{
    g_state.requestedWidth = width;
    g_state.requestedHeight = height;
    MuApplyWindowResolution(static_cast<unsigned int>(width), static_cast<unsigned int>(height), true);
}

void RestoreOriginalWindow()
{
    MuApplyWindowResolution(g_state.originalWidth, g_state.originalHeight, g_state.originalWindowed);
}

// --- capture ----------------------------------------------------------------------------------------------------

bool SavePng(const std::filesystem::path& path, const mu::FramePixels& pixels)
{
    constexpr int kBytesPerPixel = 3;
    const int width = static_cast<int>(pixels.width);
    const int height = static_cast<int>(pixels.height);
    if (width <= 0 || height <= 0 || pixels.rgb.size() != static_cast<std::size_t>(width) * height * kBytesPerPixel)
        return false;

    SDL_Surface* surface = SDL_CreateSurface(width, height, SDL_PIXELFORMAT_RGB24);
    if (surface == nullptr)
        return false;
    const std::size_t rowBytes = static_cast<std::size_t>(width) * kBytesPerPixel;
    auto* destination = static_cast<std::uint8_t*>(surface->pixels);
    for (int row = 0; row < height; ++row)
        std::memcpy(destination + static_cast<std::size_t>(row) * surface->pitch, pixels.rgb.data() + row * rowBytes,
                    rowBytes);
    const bool saved = SDL_SavePNG(surface, Core::Text::ToUtf8(path.wstring().c_str()).c_str());
    SDL_DestroySurface(surface);
    return saved;
}

std::string ActiveTransformText()
{
    const Transform active = GetActiveTransform();
    char buffer[160];
    std::snprintf(buffer, sizeof(buffer), "active=scale %.3f/%.3f offset %.1f/%.1f", active.scaleX, active.scaleY,
                  active.offsetX, active.offsetY);
    return buffer;
}

void RecordShot(const std::string& file, const mu::FramePixels& pixels)
{
    const int width = static_cast<int>(WindowWidth);
    const int height = static_cast<int>(WindowHeight);
    AppendLine(kReportFile,
               file + " | image=" + std::to_string(pixels.width) + "x" + std::to_string(pixels.height) + " | " +
                   MuDescribeWindowMetrics() + " | " + DescribeScales(width, height) + " | " + ActiveTransformText() +
                   (IsDefaultSpaceStretched() ? " | default space=stretched" : " | default space=uniform"));
}

void SaveCapture(const mu::FramePixels& pixels)
{
    std::string file = std::to_string(g_state.requestedWidth) + "x" + std::to_string(g_state.requestedHeight);
    if (static_cast<int>(pixels.width) != g_state.requestedWidth ||
        static_cast<int>(pixels.height) != g_state.requestedHeight)
        file += "_GOT" + std::to_string(pixels.width) + "x" + std::to_string(pixels.height);
    file += "_" + g_state.capture.name + ".png";

    if (!SavePng(g_state.folder / file, pixels))
    {
        Note("could not write " + file);
        return;
    }
    RecordShot(file, pixels);
}

Step CaptureStep(const char* name)
{
    return [name]()
    {
        CaptureState& capture = g_state.capture;
        if (capture.done)
        {
            capture = CaptureState{};
            return true;
        }
        if (capture.requested)
            return false;

        capture.name = name;
        if (mu::GetRenderer().RequestFramePixels())
        {
            capture.requested = true;
            return false;
        }
        if (++capture.requestAttempts < kMaxRequestAttempts)
            return false;
        Note(std::string("readback refused for ") + name);
        capture = CaptureState{};
        capture.done = true;
        return false;
    };
}

// --- shots ------------------------------------------------------------------------------------------------------

void PlaceMouse()
{
    MuPlaceVirtualMouse(static_cast<float>(WindowWidth) * kMouseXFraction,
                        static_cast<float>(WindowHeight) * kMouseYFraction);
}

void ShowServerSelect()
{
    PlaceMouse();
    CUIMng::Instance().ShowWin(&CUIMng::Instance().m_ServerSelWin);
}

void HideServerSelect()
{
    CUIMng::Instance().HideWin(&CUIMng::Instance().m_ServerSelWin);
}

void ShowLoginForm()
{
    PlaceMouse();
    CUIMng::Instance().ShowWin(&CUIMng::Instance().m_LoginWin);
}

void HideLoginForm()
{
    CUIMng::Instance().HideWin(&CUIMng::Instance().m_LoginWin);
}

void ShowOptions()
{
    PlaceMouse();
    g_pNewUISystem->Show(SEASON3B::INTERFACE_OPTION);
}

void HideOptions()
{
    g_pNewUISystem->Hide(SEASON3B::INTERFACE_OPTION);
}

void ShowInventoryAndCharacter()
{
    PlaceMouse();
    g_pNewUISystem->Show(SEASON3B::INTERFACE_INVENTORY);
    g_pNewUISystem->Show(SEASON3B::INTERFACE_CHARACTER);
}

void HideInventoryAndCharacter()
{
    g_pNewUISystem->Hide(SEASON3B::INTERFACE_INVENTORY);
    g_pNewUISystem->Hide(SEASON3B::INTERFACE_CHARACTER);
}

void ShowWindowMenu()
{
    PlaceMouse();
    g_pNewUISystem->Show(SEASON3B::INTERFACE_WINDOW_MENU);
}

void HideWindowMenu()
{
    g_pNewUISystem->Hide(SEASON3B::INTERFACE_WINDOW_MENU);
}

void BeginLoadingScreen()
{
    for (int i = 0; i < kLoadingBitmapCount; ++i)
    {
        const std::wstring file = L"Interface\\LSBg0" + std::to_wstring(i + 1) + L".JPG";
        LoadBitmap(file.c_str(), BITMAP_TITLE + i, GL_LINEAR);
    }
    g_state.loading = std::make_unique<CLoadingScene>();
    g_state.loading->Create();
    g_state.loadingOverride = true;
}

void EndLoadingScreen()
{
    g_state.loadingOverride = false;
    if (g_state.loading)
        g_state.loading->Release();
    g_state.loading.reset();
    for (int i = 0; i < kLoadingBitmapCount; ++i)
        DeleteBitmap(BITMAP_TITLE + i);
}

std::vector<Shot> ShotsFor(Group group)
{
    if (group == Group::Login)
    {
        return {{"login", PlaceMouse, nullptr},
                {"server-select", ShowServerSelect, HideServerSelect},
                {"login-form", ShowLoginForm, HideLoginForm},
                {"options", ShowOptions, HideOptions},
                {"loading", BeginLoadingScreen, EndLoadingScreen}};
    }
    if (group == Group::Character)
        return {{"character", PlaceMouse, nullptr}, {"character-options", ShowOptions, HideOptions}};
    return {{"game", PlaceMouse, nullptr},
            {"game-windows", ShowInventoryAndCharacter, HideInventoryAndCharacter},
            {"game-menu", ShowWindowMenu, HideWindowMenu},
            {"game-options", ShowOptions, HideOptions}};
}

void QueueShot(const Shot& shot)
{
    g_state.steps.push_back(Do(shot.setup));
    g_state.steps.push_back(Wait(kShotSettleFrames));
    g_state.steps.push_back(CaptureStep(shot.name));
    if (shot.teardown != nullptr)
        g_state.steps.push_back(Do(shot.teardown));
}

void QueueGroup(Group group)
{
    const auto resolutions = UI::Options::ApprovedResolutionsFor(kUnlimitedDesktop, kUnlimitedDesktop);
    const std::vector<Shot> shots = ShotsFor(group);
    for (const auto& [width, height] : resolutions)
    {
        g_state.steps.push_back(Do([width, height] { ResizeTo(width, height); }));
        g_state.steps.push_back(Wait(kResizeSettleFrames));
        for (const Shot& shot : shots)
            QueueShot(shot);
    }
    g_state.steps.push_back(Do(RestoreOriginalWindow));
    g_state.steps.push_back(Do(
        [group]
        {
            g_state.groupDone[static_cast<int>(group)] = true;
            g_state.groupRunning = false;
            Note(std::string("finished ") + kGroupNames[static_cast<int>(group)] + " screens");
        }));
}

// The screen the client is on right now, or Count while none of the checkable ones is fully up.
Group CurrentGroup()
{
    if (SceneFlag == LOG_IN_SCENE && InitLogIn)
        return Group::Login;
    if (SceneFlag == CHARACTER_SCENE && InitCharacterScene)
        return Group::Character;
    if (SceneFlag == MAIN_SCENE && InitMainScene)
        return Group::Game;
    return Group::Count;
}

void StartGroupWhenReady()
{
    const Group current = CurrentGroup();
    if (current != g_state.candidate)
    {
        g_state.candidate = current;
        g_state.candidateFrames = 0;
        return;
    }
    if (current == Group::Count || g_state.groupDone[static_cast<int>(current)])
        return;
    if (++g_state.candidateFrames < kSceneSettleFrames)
        return;

    g_state.groupRunning = true;
    g_state.running = current;
    Note(std::string("starting ") + kGroupNames[static_cast<int>(current)] + " screens");
    QueueGroup(current);
}

// The player left the screen being checked (or closed it): drop the rest of the run and put the window back.
void AbortRun()
{
    EndLoadingScreen();
    g_state.steps.clear();
    g_state.capture = CaptureState{};
    g_state.groupRunning = false;
    RestoreOriginalWindow();
    Note(std::string("stopped ") + kGroupNames[static_cast<int>(g_state.running)] +
         " screens early: the scene changed during the run");
}

void DrawLoadingScreen()
{
    FogEnable = false;
    BeginOpengl();
    mu::GetRenderer().ClearScreen();
    BeginBitmap();
    g_state.loading->Render();
    EndBitmap();
    EndOpengl();
}
} // namespace

void Initialise()
{
    if (!Requested())
        return;

    g_state.active = true;
    g_state.folder = ExecutableFolder() / kOutputFolder;
    std::error_code error;
    std::filesystem::create_directories(g_state.folder, error);
    g_state.originalWidth = WindowWidth;
    g_state.originalHeight = WindowHeight;
    g_state.originalWindowed = g_bUseWindowMode != FALSE;
    Note("resolution check requested; it captures every screen you pass through at all approved resolutions. "
         "Do not touch the mouse or keyboard while it runs.");
}

bool IsActive()
{
    return g_state.active;
}

void BeforeFrame()
{
    if (!g_state.active)
        return;
    if (!g_state.groupRunning)
    {
        StartGroupWhenReady();
        return;
    }
    if (CurrentGroup() != g_state.running)
    {
        AbortRun();
        return;
    }
    if (g_state.steps.empty())
        return;
    if (g_state.steps.front()())
        g_state.steps.pop_front();
}

void AfterFrame()
{
    CaptureState& capture = g_state.capture;
    if (!g_state.active || !capture.requested || capture.done)
        return;

    mu::FramePixels pixels;
    if (mu::GetRenderer().ConsumeFramePixels(pixels))
    {
        SaveCapture(pixels);
        capture.done = true;
        return;
    }
    if (++capture.readbackAttempts < kMaxReadbackAttempts)
        return;
    mu::GetRenderer().CancelFramePixels();
    Note("readback never arrived for " + capture.name);
    capture.done = true;
}

bool RenderOverride()
{
    if (!g_state.active || !g_state.loadingOverride || !g_state.loading)
        return false;
    DrawLoadingScreen();
    return true;
}
} // namespace UI::Scaling::ScaleCheck
