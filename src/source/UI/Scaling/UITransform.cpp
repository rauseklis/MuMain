#include "UI/Scaling/UITransform.h"

#include <algorithm>
#include <cmath>

#include "App/stdafx.h"

namespace
{
constexpr int kReferenceWidth = 640;
constexpr int kReferenceHeight = 480;
constexpr float kHudFrameHeight = 51.0f;
constexpr float kHudContentTop = 429.0f;
constexpr float kExperienceTop = 470.0f;
constexpr float kLeftBandEnd = 152.0f;
constexpr float kCenterBandStart = 152.0f;
constexpr float kCenterBandEnd = 488.0f;
constexpr float kRightBandStart = 488.0f;
// The interface never drops below the original 640 x 480 size, and has no upper limit: it grows with the window.
constexpr float kMinimumUiScale = 1.0f;
constexpr int kNormalFontPointSize = 11;
constexpr int kBigFontPointSize = 22;
constexpr int kFixedFontPointSize = 13;
// The scale text is rasterised for; set when the window size changes (see SetFontReferenceScale).
float g_fontReferenceScale = 1.0f;
// The login, loading and character screens were laid out for the whole window (their 3D view and 2D windows share one
// stretch and their legacy controls hit-test in pixels); only the game scene uses the uniform centred space.
bool g_stretchedDefaultSpace = true;
// Kept for display metrics only: window sizes are physical pixels, so the system scale is already in them.
// ponytail: one gameplay window; move scale into a window context if multi-window rendering is added.
float g_windowContentScale = 1.0f;

int GetBaseFontPointSize(UI::Scaling::FontRole role)
{
    if (role == UI::Scaling::FontRole::Big)
        return kBigFontPointSize;
    if (role == UI::Scaling::FontRole::Fixed)
        return kFixedFontPointSize;
    return kNormalFontPointSize;
}

UI::Scaling::Transform BottomHudTransform(int windowWidth, int windowHeight, float offsetX)
{
    const float scale = UI::Scaling::BottomHudScale(windowWidth, windowHeight);
    return {scale, scale, offsetX, static_cast<float>(windowHeight) - kReferenceHeight * scale, scale};
}

bool ContainsLogicalRect(const UI::Scaling::Transform& transform, float windowX, float windowY, float left,
                         float top, float right, float bottom)
{
    const float x = UI::Scaling::LogicalX(transform, windowX);
    const float y = UI::Scaling::LogicalY(transform, windowY);
    return x >= left && x < right && y >= top && y < bottom;
}

int RoundedBottomHudTop(int windowWidth, int windowHeight)
{
    const float hudTop =
        static_cast<float>(windowHeight) - kHudFrameHeight * UI::Scaling::BottomHudScale(windowWidth, windowHeight);
    return std::max(static_cast<int>(std::lround(hudTop)), 1);
}

float UniformUiScale(int windowWidth, int windowHeight)
{
    const float widthScale = static_cast<float>(windowWidth) / kReferenceWidth;
    const float heightScale = static_cast<float>(windowHeight) / kReferenceHeight;
    return std::max(std::min(widthScale, heightScale), kMinimumUiScale);
}

UI::Scaling::Transform DockTransform(int windowWidth, int windowHeight)
{
    const float scale = UniformUiScale(windowWidth, windowHeight);
    const float offsetY = static_cast<float>(RoundedBottomHudTop(windowWidth, windowHeight))
                          - UI::Scaling::DockLogicalBottom * scale;
    return {scale, scale, 0.0f, offsetY, scale};
}
}

UI::Scaling::Transform UI::Scaling::ScreenOverlayTransform(int windowWidth, int windowHeight)
{
    const float scaleY = static_cast<float>(windowHeight) / kReferenceHeight;
    return {
        static_cast<float>(windowWidth) / kReferenceWidth,
        scaleY,
        0.0f,
        0.0f,
        scaleY,
    };
}

UI::Scaling::Transform UI::Scaling::ReferenceTransform(int windowWidth, int windowHeight)
{
    if (g_stretchedDefaultSpace)
        return ScreenOverlayTransform(windowWidth, windowHeight);
    return BottomHudCenterTransform(windowWidth, windowHeight);
}

bool UI::Scaling::IsDefaultSpaceStretched()
{
    return g_stretchedDefaultSpace;
}

void UI::Scaling::SetDefaultSpaceStretched(bool stretched)
{
    g_stretchedDefaultSpace = stretched;
}

int UI::Scaling::WindowPixelX(int windowWidth, int windowHeight, float logicalX)
{
    return static_cast<int>(std::lround(PositionX(ReferenceTransform(windowWidth, windowHeight), logicalX)));
}

int UI::Scaling::WindowPixelY(int windowWidth, int windowHeight, float logicalY)
{
    return static_cast<int>(std::lround(PositionY(ReferenceTransform(windowWidth, windowHeight), logicalY)));
}

UI::Scaling::Viewport UI::Scaling::FullReferenceViewport()
{
    return {0, 0, kReferenceWidth, kReferenceHeight};
}

UI::Scaling::Transform UI::Scaling::LegacyUiTransform(int windowWidth, int windowHeight)
{
    Transform transform = ReferenceTransform(windowWidth, windowHeight);
    if (g_stretchedDefaultSpace)
        transform.typographyScale = 1.0f;
    return transform;
}

UI::Scaling::Transform UI::Scaling::PanelTransform(int windowWidth, int windowHeight)
{
    const float scale = UniformUiScale(windowWidth, windowHeight);
    return {
        scale,
        scale,
        (static_cast<float>(windowWidth) - kReferenceWidth * scale) * 0.5f,
        (static_cast<float>(windowHeight) - kReferenceHeight * scale) * 0.5f,
        scale,
    };
}

float UI::Scaling::ReferenceUniformScale(int windowWidth, int windowHeight)
{
    const float widthScale = static_cast<float>(windowWidth) / kReferenceWidth;
    const float heightScale = static_cast<float>(windowHeight) / kReferenceHeight;
    return std::min(widthScale, heightScale);
}

// The offset lines the whole logical pixel under the mouse up with the window position, so the cursor follows the
// mouse smoothly (logical mouse coordinates are integers) while the scale stays uniform. The tiny bias keeps the
// floor in ScopedActiveTransform from rounding down on float error.
UI::Scaling::Transform UI::Scaling::CursorTransform(int windowWidth, int windowHeight, float windowX, float windowY)
{
    constexpr float kLogicalPixelBias = 0.001f;
    const float scale = ReferenceUniformScale(windowWidth, windowHeight);
    const float logicalX = std::floor(windowX / scale) + kLogicalPixelBias;
    const float logicalY = std::floor(windowY / scale) + kLogicalPixelBias;
    return {scale, scale, windowX - logicalX * scale, windowY - logicalY * scale, scale};
}

float UI::Scaling::BottomHudScale(int windowWidth, int windowHeight)
{
    const float widthScale = static_cast<float>(windowWidth) / kReferenceWidth;
    const float heightScale = static_cast<float>(windowHeight) / kReferenceHeight;
    return std::max(std::min(widthScale, heightScale), kMinimumUiScale);
}

// The three HUD regions share one centred 640-wide group, so the bar stays contiguous like the original client at
// any window width. The experience bar uses the same group, so it is exactly as wide as the interface above it.
UI::Scaling::Transform UI::Scaling::BottomHudLeftTransform(int windowWidth, int windowHeight)
{
    return BottomHudCenterTransform(windowWidth, windowHeight);
}

UI::Scaling::Transform UI::Scaling::BottomHudCenterTransform(int windowWidth, int windowHeight)
{
    const float scale = BottomHudScale(windowWidth, windowHeight);
    return BottomHudTransform(windowWidth, windowHeight,
                              static_cast<float>(windowWidth) * 0.5f - 320.0f * scale);
}

UI::Scaling::Transform UI::Scaling::BottomHudRightTransform(int windowWidth, int windowHeight)
{
    return BottomHudCenterTransform(windowWidth, windowHeight);
}

UI::Scaling::Transform UI::Scaling::BottomHudExperienceTransform(int windowWidth, int windowHeight)
{
    return BottomHudCenterTransform(windowWidth, windowHeight);
}

UI::Scaling::Transform UI::Scaling::BottomHudLeftEdgeTransform(int windowWidth, int windowHeight)
{
    return BottomHudTransform(windowWidth, windowHeight, 0.0f);
}

UI::Scaling::Transform UI::Scaling::DockLeftTransform(int windowWidth, int windowHeight)
{
    Transform transform = DockTransform(windowWidth, windowHeight);
    transform.offsetX = 0.0f;
    return transform;
}

UI::Scaling::Transform UI::Scaling::DockRightTransform(int windowWidth, int windowHeight)
{
    Transform transform = DockTransform(windowWidth, windowHeight);
    transform.offsetX = static_cast<float>(windowWidth) - kReferenceWidth * transform.scaleX;
    return transform;
}

UI::Scaling::Transform UI::Scaling::PanelDockRightTransform(int windowWidth, int windowHeight)
{
    Transform transform = PanelTransform(windowWidth, windowHeight);
    transform.offsetX = static_cast<float>(windowWidth) - kReferenceWidth * transform.scaleX;
    return transform;
}

UI::Scaling::Transform UI::Scaling::FloatingWorkspaceTransform(int windowWidth, int windowHeight)
{
    const float scale = UniformUiScale(windowWidth, windowHeight);
    return {scale, scale, 0.0f, 0.0f, scale};
}

UI::Scaling::Viewport UI::Scaling::FloatingWorkspaceBounds(int windowWidth, int windowHeight)
{
    const Transform transform = FloatingWorkspaceTransform(windowWidth, windowHeight);
    return {
        0,
        0,
        std::max(static_cast<int>(std::floor(static_cast<float>(windowWidth) / transform.scaleX)), 1),
        std::max(static_cast<int>(std::floor(static_cast<float>(windowHeight) / transform.scaleY)), 1),
    };
}

float UI::Scaling::ScreenOverlayContentHeight(int windowWidth, int windowHeight)
{
    const Transform transform = ScreenOverlayTransform(windowWidth, windowHeight);
    const float physicalHeight =
        static_cast<float>(windowHeight) - kHudFrameHeight * BottomHudScale(windowWidth, windowHeight);
    return physicalHeight / transform.scaleY;
}

float UI::Scaling::FloatingWorkspaceContentHeight(int windowWidth, int windowHeight)
{
    const Transform transform = FloatingWorkspaceTransform(windowWidth, windowHeight);
    const float physicalHeight =
        static_cast<float>(windowHeight) - kHudFrameHeight * BottomHudScale(windowWidth, windowHeight);
    return physicalHeight / transform.scaleY;
}

UI::Scaling::Viewport UI::Scaling::WorldViewport(int windowWidth, int windowHeight, bool)
{
    const int physicalWidth = std::max(windowWidth, 1);
    return {0, 0, physicalWidth, std::max(windowHeight, 1)};
}

float UI::Scaling::WorldViewportAspect(int windowWidth, int windowHeight, bool topViewEnabled)
{
    const Viewport viewport = WorldViewport(windowWidth, windowHeight, topViewEnabled);
    return static_cast<float>(viewport.width) / viewport.height;
}

bool UI::Scaling::BottomHudContainsWindowPoint(int windowWidth, int windowHeight, float windowX, float windowY)
{
    const Transform experience = BottomHudExperienceTransform(windowWidth, windowHeight);
    if (ContainsLogicalRect(experience, windowX, windowY, 0.0f, kExperienceTop,
                            static_cast<float>(kReferenceWidth), static_cast<float>(kReferenceHeight)))
        return true;

    const Transform left = BottomHudLeftTransform(windowWidth, windowHeight);
    if (ContainsLogicalRect(left, windowX, windowY, 0.0f, kHudContentTop, kLeftBandEnd,
                            static_cast<float>(kReferenceHeight)))
        return true;

    const Transform center = BottomHudCenterTransform(windowWidth, windowHeight);
    if (ContainsLogicalRect(center, windowX, windowY, kCenterBandStart, kHudContentTop, kCenterBandEnd,
                            static_cast<float>(kReferenceHeight)))
        return true;

    const Transform right = BottomHudRightTransform(windowWidth, windowHeight);
    return ContainsLogicalRect(right, windowX, windowY, kRightBandStart, kHudContentTop,
                               static_cast<float>(kReferenceWidth), static_cast<float>(kReferenceHeight));
}

UI::Scaling::Transform UI::Scaling::TransformForLayout(LayoutMode mode, int windowWidth, int windowHeight)
{
    if (mode == LayoutMode::Hud || mode == LayoutMode::WorldOverlay)
        return ReferenceTransform(windowWidth, windowHeight);
    if (mode == LayoutMode::HudLeft)
        return BottomHudLeftTransform(windowWidth, windowHeight);
    if (mode == LayoutMode::HudCenter)
        return BottomHudCenterTransform(windowWidth, windowHeight);
    if (mode == LayoutMode::HudRight)
        return BottomHudRightTransform(windowWidth, windowHeight);
    if (mode == LayoutMode::HudExperience)
        return BottomHudExperienceTransform(windowWidth, windowHeight);
    if (mode == LayoutMode::HudLeftEdge)
        return BottomHudLeftEdgeTransform(windowWidth, windowHeight);
    if (mode == LayoutMode::DockLeft)
        return DockLeftTransform(windowWidth, windowHeight);
    if (mode == LayoutMode::DockRight)
        return DockRightTransform(windowWidth, windowHeight);
    if (mode == LayoutMode::PanelDockRight)
        return PanelDockRightTransform(windowWidth, windowHeight);
    if (mode == LayoutMode::FloatingWorkspace)
        return FloatingWorkspaceTransform(windowWidth, windowHeight);
    return PanelTransform(windowWidth, windowHeight);
}

float UI::Scaling::PositionX(const Transform& transform, float x)
{
    return x * transform.scaleX + transform.offsetX;
}

float UI::Scaling::PositionY(const Transform& transform, float y)
{
    return y * transform.scaleY + transform.offsetY;
}

float UI::Scaling::SizeX(const Transform& transform, float width)
{
    return width * transform.scaleX;
}

float UI::Scaling::SizeY(const Transform& transform, float height)
{
    return height * transform.scaleY;
}

UI::Scaling::Viewport UI::Scaling::ViewportForLogicalRect(const Transform& transform, float x, float y, float width,
                                                          float height)
{
    return {
        static_cast<int>(std::lround(PositionX(transform, x))),
        static_cast<int>(std::lround(PositionY(transform, y))),
        std::max(static_cast<int>(std::lround(SizeX(transform, width))), 1),
        std::max(static_cast<int>(std::lround(SizeY(transform, height))), 1),
    };
}

float UI::Scaling::LogicalX(const Transform& transform, float windowX)
{
    return (windowX - transform.offsetX) / transform.scaleX;
}

float UI::Scaling::LogicalY(const Transform& transform, float windowY)
{
    return (windowY - transform.offsetY) / transform.scaleY;
}

UI::Scaling::Position UI::Scaling::CenteredLogicalPosition(const Transform& transform, float windowX, float windowY,
                                                            float width, float height)
{
    return {LogicalX(transform, windowX) - width * 0.5f, LogicalY(transform, windowY) - height * 0.5f};
}

int UI::Scaling::MinimumFontPointSize(FontRole role)
{
    return GetBaseFontPointSize(role);
}

// The largest size a role is drawn at: the size its glyphs are rasterised for, so text is only ever scaled down.
int UI::Scaling::MaximumFontPointSize(FontRole role)
{
    return CachedFontPointSize(role);
}

int UI::Scaling::CachedFontPointSize(FontRole role)
{
    return std::max(static_cast<int>(std::lround(GetBaseFontPointSize(role) * g_fontReferenceScale)), 1);
}

// Text grows with the layout scale exactly like the art around it: base size x scale.
int UI::Scaling::FontPointSize(FontRole role, const Transform& transform)
{
    const float scale = std::max(transform.typographyScale, kMinimumUiScale);
    return static_cast<int>(std::lround(GetBaseFontPointSize(role) * scale));
}

float UI::Scaling::FontScaleForBounds(FontRole role, const Transform& transform, float measuredWidth,
                                      float measuredHeight, float boxWidth, float boxHeight)
{
    const float maximum = static_cast<float>(MaximumFontPointSize(role));
    const float minimumScale = static_cast<float>(MinimumFontPointSize(role)) / maximum;
    float scale = static_cast<float>(FontPointSize(role, transform)) / maximum;

    if (boxWidth > 0.0f && measuredWidth > 0.0f)
        scale = std::min(scale, boxWidth / measuredWidth);
    if (boxHeight > 0.0f && measuredHeight > 0.0f)
        scale = std::min(scale, boxHeight / measuredHeight);

    return std::clamp(scale, minimumScale, 1.0f);
}

void UI::Scaling::SetFontReferenceScale(float scale)
{
    g_fontReferenceScale = std::isfinite(scale) ? std::max(scale, kMinimumUiScale) : kMinimumUiScale;
}

float UI::Scaling::ContentScaleFromMetrics(float displayScale, float pixelDensity)
{
    if (!std::isfinite(displayScale) || !std::isfinite(pixelDensity) || displayScale <= 0.0f || pixelDensity <= 0.0f)
        return 1.0f;
    return displayScale / pixelDensity;
}

float UI::Scaling::GetWindowContentScale()
{
    return g_windowContentScale;
}

void UI::Scaling::SetWindowContentScale(float contentScale)
{
    g_windowContentScale = std::isfinite(contentScale) && contentScale > 0.0f ? contentScale : 1.0f;
}

UI::Scaling::Transform UI::Scaling::GetActiveTransform()
{
    return {g_fScreenRate_x, g_fScreenRate_y, g_fScreenOffset_x, g_fScreenOffset_y, g_fTypographyScale};
}

void UI::Scaling::SetActiveTransform(const Transform& transform)
{
    g_fScreenRate_x = transform.scaleX;
    g_fScreenRate_y = transform.scaleY;
    g_fScreenOffset_x = transform.offsetX;
    g_fScreenOffset_y = transform.offsetY;
    g_fTypographyScale = transform.typographyScale;
}

UI::Scaling::ScopedActiveTransform::ScopedActiveTransform(const Transform& transform, bool transformMouse)
    : m_previousTransform(GetActiveTransform()),
      m_previousMouseX(MouseX),
      m_previousMouseY(MouseY),
      m_restoreMouse(transformMouse)
{
    SetActiveTransform(transform);
    if (!m_restoreMouse)
        return;

    MouseX = static_cast<int>(std::floor(LogicalX(transform, g_fWindowMouseX)));
    MouseY = static_cast<int>(std::floor(LogicalY(transform, g_fWindowMouseY)));
}

UI::Scaling::ScopedActiveTransform::~ScopedActiveTransform()
{
    if (m_restoreMouse)
    {
        MouseX = m_previousMouseX;
        MouseY = m_previousMouseY;
    }
    SetActiveTransform(m_previousTransform);
}
