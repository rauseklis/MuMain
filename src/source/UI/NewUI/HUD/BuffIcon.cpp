#include "stdafx.h"

#include "UI/NewUI/HUD/BuffIcon.h"

#include "Render/Textures/ZzzTexture.h"
#include "UI/NewUI/HUD/NewUIBuffWindow.h"

namespace UI::Buffs::Icon
{
namespace
{
constexpr float SheetSize = 256.0f;
}

void Render(eBuffState eBuffType, float x, float y, float width, float height)
{
    int iWidthIndex, iHeightIndex;
    float u, v;

    if (eBuffType < 81) // eBuff_Berserker
    {
        iWidthIndex = (eBuffType - 1) % 10;
        iHeightIndex = (eBuffType - 1) / 10;

        u = iWidthIndex * SourceWidth / SheetSize;
        v = iHeightIndex * SourceHeight / SheetSize;

        RenderBitmap(SEASON3B::CNewUIBuffWindow::IMAGE_BUFF_STATUS, x, y, width, height, u, v, SourceWidth / SheetSize,
                     SourceHeight / SheetSize);
    }
    else if (eBuffType < 161)
    {
        // eBuff_Santa
        iWidthIndex = (eBuffType - 81) % 10;  // eBuff_Berserker
        iHeightIndex = (eBuffType - 81) / 10; // eBuff_Berserker

        u = iWidthIndex * SourceWidth / SheetSize;
        v = iHeightIndex * SourceHeight / SheetSize;

        RenderBitmap(SEASON3B::CNewUIBuffWindow::IMAGE_BUFF_STATUS2, x, y, width, height, u, v, SourceWidth / SheetSize,
                     SourceHeight / SheetSize);
    }
    else
    {
        const int index = eBuffType - 161;
        u = (index % 10) * SourceWidth / SheetSize;
        v = (index / 10) * SourceHeight / SheetSize;
        RenderBitmap(SEASON3B::CNewUIBuffWindow::IMAGE_BUFF_STATUS3, x, y, width, height, u, v, SourceWidth / SheetSize,
                     SourceHeight / SheetSize);
    }
}
} // namespace UI::Buffs::Icon
