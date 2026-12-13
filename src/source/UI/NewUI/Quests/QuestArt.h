#pragma once

#include "UI/NewUI/Quests/QuestBoard.h"

// The pieces the Quest Master's screens are drawn from, all of them interface textures of the game.
namespace UI::Quests::Art
{
    inline constexpr int WindowWidth = 190;

    enum class Face
    {
        Normal,
        Over,
        Off,
    };

    void GoldText();
    void PlainText();
    void QuietText();
    void BrightText();
    void GoodText();

    void Centered(const POINT& window, int y, const wchar_t* text);
    void Image(const POINT& window, GLuint image, const Board::Rect& target, float sx, float sy, float sw, float sh);
    bool IsHovered(const POINT& window, const Board::Rect& rect);

    // The frame which the inventory and character windows draw around their lists.
    void Table(const POINT& window, const Board::Rect& table);
    // The stat box of the character window: a stone label on the left, a black field for the value.
    void ValueBox(const POINT& window, int y, const wchar_t* label, const wchar_t* value, void (*valueColor)());
    // The black field of the stat box on its own, framed at both ends.
    void BlackField(const POINT& window, const Board::Rect& field);
    // The divider of the quest windows.
    void Divider(const POINT& window, int y);

    void BigButton(const POINT& window, const Board::Rect& rect, const wchar_t* label, void (*labelColor)());
    void MediumButton(const POINT& window, const Board::Rect& rect, const wchar_t* label);
    void SmallButtonFace(const POINT& window, const Board::Rect& rect, Face face);
    // The background of the one quest of the list which can be taken.
    void ListButtonFace(const POINT& window, const Board::Rect& rect);
}
