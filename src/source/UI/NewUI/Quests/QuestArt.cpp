#include "stdafx.h"
#include "UI/NewUI/Quests/QuestArt.h"

#include "UI/NewUI/NewUISystem.h"

using namespace SEASON3B;
using UI::Quests::Board::Rect;

namespace
{
    constexpr int TableEdge = 14;
    constexpr int TableShadeInset = 3;
    constexpr unsigned int TableShade = 0x78000000;

    constexpr int DividerWidth = 188;
    constexpr int DividerHeight = 21;

    constexpr int ValueBoxLeft = 11;
    constexpr int ValueBoxWidth = 170;
    constexpr int ValueBoxHeight = 21;
    constexpr int ValueBoxLabelWidth = 76;
    constexpr int ValueBoxValueLeft = 89;
    constexpr int ValueBoxValueWidth = 86;
    constexpr int ValueBoxTextY = 5;
    constexpr float ValueBoxRightEnd = static_cast<float>(ValueBoxWidth);

    // Where the states of the button textures are, in texels.
    struct ButtonArt
    {
        float width;
        float stateHeight;
    };
    constexpr ButtonArt Big = { 180.f, 29.f };
    constexpr ButtonArt Medium = { 108.f, 29.f };
    constexpr ButtonArt Small = { 54.f, 23.f };

    void SetColor(int red, int green, int blue)
    {
        g_pRenderText->SetTextColor(red, green, blue, 255);
    }

    void ButtonImage(const POINT& window, GLuint image, const ButtonArt& art, UI::Quests::Art::Face face, const Rect& rect)
    {
        UI::Quests::Art::Image(window, image, rect, 0.f, art.stateHeight * static_cast<int>(face), art.width, art.stateHeight);
    }

    void LabelledButton(const POINT& window, GLuint image, const ButtonArt& art, const Rect& rect, const wchar_t* label,
        void (*labelColor)())
    {
        using UI::Quests::Art::Face;
        ButtonImage(window, image, art, UI::Quests::Art::IsHovered(window, rect) ? Face::Over : Face::Normal, rect);
        g_pRenderText->SetFont(g_hFontBold);
        labelColor();
        g_pRenderText->RenderText(window.x + rect.x, window.y + rect.y + (rect.height - 10) / 2, label, rect.width, 0,
            RT3_SORT_CENTER);
    }
}

namespace UI::Quests::Art
{
    void GoldText() { SetColor(242, 199, 102); }
    void PlainText() { SetColor(232, 217, 189); }
    void QuietText() { SetColor(130, 122, 110); }
    void BrightText() { SetColor(255, 227, 161); }
    void GoodText() { SetColor(150, 230, 80); }

    void Centered(const POINT& window, int y, const wchar_t* text)
    {
        g_pRenderText->RenderText(window.x, window.y + y, text, WindowWidth, 0, RT3_SORT_CENTER);
    }

    void Image(const POINT& window, GLuint image, const Rect& target, float sx, float sy, float sw, float sh)
    {
        RenderImageStretch(image, static_cast<float>(window.x + target.x), static_cast<float>(window.y + target.y),
            static_cast<float>(target.width), static_cast<float>(target.height), sx, sy, sw, sh);
    }

    bool IsHovered(const POINT& window, const Rect& rect)
    {
        return rect.Contains(MouseX - window.x, MouseY - window.y);
    }

    void Table(const POINT& window, const Rect& table)
    {
        const float x = static_cast<float>(window.x + table.x);
        const float y = static_cast<float>(window.y + table.y);
        ::RenderColorQuadARGB(x + TableShadeInset, y + TableShadeInset, static_cast<float>(table.width - 2 * TableShadeInset),
            static_cast<float>(table.height - 2 * TableShadeInset), TableShade);
        ::EnableAlphaTest();

        const int right = table.x + table.width - TableEdge;
        const int bottom = table.y + table.height - TableEdge;
        const int innerWidth = table.width - 2 * TableEdge;
        const int innerHeight = table.height - 2 * TableEdge;
        const auto edge = [&window](GLuint image, const Rect& target, float sw, float sh)
        {
            Image(window, image, target, 0.f, 0.f, sw, sh);
        };

        constexpr float Corner = static_cast<float>(TableEdge);
        edge(CNewUIInventoryCtrl::IMAGE_ITEM_TABLE_TOP_LEFT, { table.x, table.y, TableEdge, TableEdge }, Corner, Corner);
        edge(CNewUIInventoryCtrl::IMAGE_ITEM_TABLE_TOP_RIGHT, { right, table.y, TableEdge, TableEdge }, Corner, Corner);
        edge(CNewUIInventoryCtrl::IMAGE_ITEM_TABLE_BOTTOM_LEFT, { table.x, bottom, TableEdge, TableEdge }, Corner, Corner);
        edge(CNewUIInventoryCtrl::IMAGE_ITEM_TABLE_BOTTOM_RIGHT, { right, bottom, TableEdge, TableEdge }, Corner, Corner);
        edge(CNewUIInventoryCtrl::IMAGE_ITEM_TABLE_TOP_PIXEL, { table.x + TableEdge, table.y, innerWidth, TableEdge }, 1.f, Corner);
        edge(CNewUIInventoryCtrl::IMAGE_ITEM_TABLE_BOTTOM_PIXEL, { table.x + TableEdge, bottom, innerWidth, TableEdge }, 1.f, Corner);
        edge(CNewUIInventoryCtrl::IMAGE_ITEM_TABLE_LEFT_PIXEL, { table.x, table.y + TableEdge, TableEdge, innerHeight }, Corner, 1.f);
        edge(CNewUIInventoryCtrl::IMAGE_ITEM_TABLE_RIGHT_PIXEL, { right, table.y + TableEdge, TableEdge, innerHeight }, Corner, 1.f);
    }

    void ValueBox(const POINT& window, int y, const wchar_t* label, const wchar_t* value, void (*valueColor)())
    {
        Image(window, CNewUICharacterInfoWindow::IMAGE_CHAINFO_TEXTBOX, { ValueBoxLeft, y, ValueBoxWidth, ValueBoxHeight },
            0.f, 0.f, static_cast<float>(ValueBoxWidth), static_cast<float>(ValueBoxHeight));

        g_pRenderText->SetFont(g_hFontBold);
        GoldText();
        g_pRenderText->RenderText(window.x + ValueBoxLeft, window.y + y + ValueBoxTextY, label, ValueBoxLabelWidth, 0,
            RT3_SORT_CENTER);
        g_pRenderText->SetFont(g_hFont);
        valueColor();
        g_pRenderText->RenderText(window.x + ValueBoxValueLeft, window.y + y + ValueBoxTextY, value, ValueBoxValueWidth, 0,
            RT3_SORT_CENTER);
    }

    void BlackField(const POINT& window, const Rect& field)
    {
        // Only the right end of the box's field has a frame of its own, so the left half is its mirror image.
        // The source extents make RenderImageStretch sample the same texels from right to left.
        const int half = field.width / 2;
        const float texels = static_cast<float>(half);
        constexpr float Height = static_cast<float>(ValueBoxHeight);
        Image(window, CNewUICharacterInfoWindow::IMAGE_CHAINFO_TEXTBOX, { field.x, field.y, half, field.height },
            ValueBoxRightEnd - 1.f, 0.f, 2.f - texels, Height);
        Image(window, CNewUICharacterInfoWindow::IMAGE_CHAINFO_TEXTBOX, { field.x + half, field.y, field.width - half, field.height },
            ValueBoxRightEnd - texels, 0.f, texels, Height);
    }

    void Divider(const POINT& window, int y)
    {
        Image(window, CNewUIMyQuestInfoWindow::IMAGE_MYQUEST_LINE, { 1, y, DividerWidth, DividerHeight }, 0.f, 0.f,
            static_cast<float>(DividerWidth), static_cast<float>(DividerHeight));
    }

    void BigButton(const POINT& window, const Rect& rect, const wchar_t* label, void (*labelColor)())
    {
        LabelledButton(window, CNewUIMessageBoxMng::IMAGE_MSGBOX_BTN_EMPTY_BIG, Big, rect, label, labelColor);
    }

    void MediumButton(const POINT& window, const Rect& rect, const wchar_t* label)
    {
        LabelledButton(window, CNewUIMessageBoxMng::IMAGE_MSGBOX_BTN_EMPTY, Medium, rect, label, GoldText);
    }

    void SmallButtonFace(const POINT& window, const Rect& rect, Face face)
    {
        ButtonImage(window, CNewUIMessageBoxMng::IMAGE_MSGBOX_BTN_EMPTY_VERY_SMALL, Small, face, rect);
    }

    void ListButtonFace(const POINT& window, const Rect& rect)
    {
        ButtonImage(window, CNewUIMessageBoxMng::IMAGE_MSGBOX_BTN_EMPTY_BIG, Big,
            IsHovered(window, rect) ? Face::Over : Face::Normal, rect);
    }
}
