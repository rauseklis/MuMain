#pragma once

namespace UI::Scaling
{
    inline constexpr int DockLogicalBottom = 432;

    struct Transform
    {
        float scaleX;
        float scaleY;
        float offsetX;
        float offsetY;
        float typographyScale;
    };

    struct Viewport
    {
        int x;
        int y;
        int width;
        int height;
    };

    struct Position
    {
        float x;
        float y;
    };

    enum class FontRole
    {
        Normal,
        Bold,
        Big,
        Fixed,
    };

    enum class LayoutMode
    {
        Hud,
        HudLeft,
        HudCenter,
        HudRight,
        HudExperience,
        // The bottom HUD scale, anchored to the left edge: the chat log and chat input, which sit at the screen's
        // bottom-left corner on a wide window instead of floating in the centred 4:3 block.
        HudLeftEdge,
        DockLeft,
        DockRight,
        // The dialog scale, but anchored to the right edge like DockRight: a dialog-sized window that has to sit beside
        // a docked one (the Auction House's Sell tab beside the inventory) without growing past the other dialogs.
        PanelDockRight,
        FloatingWorkspace,
        Dialog,
        WorldOverlay,
    };

    class ScopedActiveTransform
    {
    public:
        explicit ScopedActiveTransform(const Transform& transform, bool transformMouse = false);
        ~ScopedActiveTransform();
        ScopedActiveTransform(const ScopedActiveTransform&) = delete;
        ScopedActiveTransform& operator=(const ScopedActiveTransform&) = delete;

    private:
        Transform m_previousTransform;
        int m_previousMouseX;
        int m_previousMouseY;
        bool m_restoreMouse;
    };

    // The window-wide stretch (X = W/640, Y = H/480). Only for effects that must cover the whole window (screen tints,
    // fades, weather); everything with proportions uses ReferenceTransform.
    Transform ScreenOverlayTransform(int windowWidth, int windowHeight);
    // The default 2D space: the 640 x 480 reference scaled uniformly, centred horizontally and bottom-aligned (the
    // same space as the bottom HUD). Mouse, world overlays (name tags, tooltips) and the legacy login/character
    // screens use it, so nothing is stretched on wide windows.
    Transform ReferenceTransform(int windowWidth, int windowHeight);
    // True on the login, loading and character screens: the default 2D space is then the window-wide stretch.
    bool IsDefaultSpaceStretched();
    void SetDefaultSpaceStretched(bool stretched);
    Viewport FullReferenceViewport();
    Transform LegacyUiTransform(int windowWidth, int windowHeight);
    Transform PanelTransform(int windowWidth, int windowHeight);
    // Window pixel of a logical point in the default 2D space (where the mouse is warped or an IME window is placed).
    int WindowPixelX(int windowWidth, int windowHeight, float logicalX);
    int WindowPixelY(int windowWidth, int windowHeight, float logicalY);
    // Uniform scale of the 640x480 reference inside the window; the one scale the cursor is drawn with.
    float ReferenceUniformScale(int windowWidth, int windowHeight);
    // Uniform transform for the mouse cursor: square pixels, hotspot exactly at the window position (windowX, windowY).
    Transform CursorTransform(int windowWidth, int windowHeight, float windowX, float windowY);
    float BottomHudScale(int windowWidth, int windowHeight);
    Transform BottomHudLeftTransform(int windowWidth, int windowHeight);
    Transform BottomHudCenterTransform(int windowWidth, int windowHeight);
    Transform BottomHudRightTransform(int windowWidth, int windowHeight);
    Transform BottomHudExperienceTransform(int windowWidth, int windowHeight);
    Transform BottomHudLeftEdgeTransform(int windowWidth, int windowHeight);
    Transform DockLeftTransform(int windowWidth, int windowHeight);
    Transform DockRightTransform(int windowWidth, int windowHeight);
    Transform PanelDockRightTransform(int windowWidth, int windowHeight);
    Transform FloatingWorkspaceTransform(int windowWidth, int windowHeight);
    Viewport FloatingWorkspaceBounds(int windowWidth, int windowHeight);
    float ScreenOverlayContentHeight(int windowWidth, int windowHeight);
    float FloatingWorkspaceContentHeight(int windowWidth, int windowHeight);
    Viewport WorldViewport(int windowWidth, int windowHeight, bool topViewEnabled);
    float WorldViewportAspect(int windowWidth, int windowHeight, bool topViewEnabled);
    bool BottomHudContainsWindowPoint(int windowWidth, int windowHeight, float windowX, float windowY);
    Transform TransformForLayout(LayoutMode mode, int windowWidth, int windowHeight);
    float PositionX(const Transform& transform, float x);
    float PositionY(const Transform& transform, float y);
    float SizeX(const Transform& transform, float width);
    float SizeY(const Transform& transform, float height);
    Viewport ViewportForLogicalRect(const Transform& transform, float x, float y, float width, float height);
    float LogicalX(const Transform& transform, float windowX);
    float LogicalY(const Transform& transform, float windowY);
    Position CenteredLogicalPosition(const Transform& transform, float windowX, float windowY, float width,
                                     float height);
    int MinimumFontPointSize(FontRole role);
    int MaximumFontPointSize(FontRole role);
    int CachedFontPointSize(FontRole role);
    int FontPointSize(FontRole role, const Transform& transform);
    // The scale glyphs are rasterised for: the largest layout scale the current window uses.
    void SetFontReferenceScale(float scale);
    float FontScaleForBounds(FontRole role, const Transform& transform, float measuredWidth, float measuredHeight,
                             float boxWidth, float boxHeight);
    float ContentScaleFromMetrics(float displayScale, float pixelDensity);
    float GetWindowContentScale();
    void SetWindowContentScale(float contentScale);
    Transform GetActiveTransform();
    void SetActiveTransform(const Transform& transform);
}
