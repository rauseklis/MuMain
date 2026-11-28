#include "UI/Scaling/ScaleReport.h"

#include <cstdio>

#include "UI/Scaling/UITransform.h"

std::string UI::Scaling::DescribeScales(int windowWidth, int windowHeight)
{
    constexpr float kCursorLogicalSize = 24.0f;
    constexpr int kReportBufferSize = 320;

    const Transform overlay = ScreenOverlayTransform(windowWidth, windowHeight);
    const Transform panel = PanelTransform(windowWidth, windowHeight);
    const Transform dock = DockRightTransform(windowWidth, windowHeight);
    const Transform cursor = CursorTransform(windowWidth, windowHeight, 0.0f, 0.0f);

    char buffer[kReportBufferSize];
    std::snprintf(buffer, sizeof(buffer),
                  "window=%dx%d content=%.2f uniform=%.3f overlay=%.3f/%.3f hud=%.3f panel=%.3f dock=%.3f "
                  "cursor=%.0fx%.0fpx font=%d/%d/%dpt",
                  windowWidth, windowHeight, GetWindowContentScale(), ReferenceUniformScale(windowWidth, windowHeight),
                  overlay.scaleX, overlay.scaleY, BottomHudScale(windowWidth, windowHeight), panel.scaleX, dock.scaleX,
                  kCursorLogicalSize * cursor.scaleX, kCursorLogicalSize * cursor.scaleY,
                  FontPointSize(FontRole::Normal, panel), FontPointSize(FontRole::Big, panel),
                  FontPointSize(FontRole::Fixed, panel));
    return buffer;
}
