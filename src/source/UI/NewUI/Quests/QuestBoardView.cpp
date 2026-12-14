#include "stdafx.h"
#include "UI/NewUI/Quests/QuestBoardView.h"

#include "GameLogic/Quests/QuestMng.h"
#include "I18N/All.h"
#include "UI/NewUI/NewUISystem.h"
#include "UI/NewUI/Quests/QuestArt.h"
#include "World/MapInfra/MapManager.h"

using namespace SEASON3B;
using namespace UI::Quests;
using Board::Rect;

namespace
{
    constexpr int ChapterY = 46;
    constexpr int DividerY = 55;
    constexpr int GreetingY = 77;
    constexpr int LineHeight = 12;
    constexpr int StageBoxY = 104;
    constexpr int TotalBoxY = 125;

    constexpr int RowIconLeft = 4;
    constexpr int RowTextLeft = 25;
    constexpr int RowTextWidth = 130;
    constexpr int RowStateWidth = 40;
    constexpr int RowStateInset = 12; // the right-aligned text runs a few units past its box
    constexpr size_t LongestTitleBesideState = 18;
    constexpr int RowTextY = 5;
    constexpr int PageLabelY = 361;

    constexpr float ScrollIconWidth = 36.f;
    constexpr float ScrollIconStateHeight = 29.f;
    constexpr float ArrowWidth = 17.f;
    constexpr float ArrowStateHeight = 18.f;
    constexpr int ArrowDrawWidth = 8; // inside the bevel of the small button
    constexpr int ArrowDrawHeight = 10;

    std::wstring TitleOf(DWORD quest)
    {
        const wchar_t* title = g_QuestMng.GetSubject(Board::StartOf(quest));
        return title != nullptr ? title : L"";
    }

    void RenderHeader(const BoardView::State& state)
    {
        g_pRenderText->SetFont(g_hFontBold);
        Art::GoldText();
        Art::Centered(state.window, ChapterY, I18N::Game::QuestBoardChapter);
        Art::Divider(state.window, DividerY);

        g_pRenderText->SetFont(g_hFont);
        Art::PlainText();
        Art::Centered(state.window, GreetingY, I18N::Game::QuestBoardGreetingFirst);
        Art::Centered(state.window, GreetingY + LineHeight, I18N::Game::QuestBoardGreetingSecond);
    }

    void RenderCount(const POINT& window, int y, const wchar_t* label, int done, int total)
    {
        wchar_t value[32];
        ::mu_swprintf(value, I18N::Game::QuestBoardCount, done, total);
        Art::ValueBox(window, y, label, value, Art::PlainText);
    }

    // The seven Kalimas share one name, so their level is added.
    std::wstring MapNameOfBlock(int block)
    {
        const int world = Board::WorldOfBlock(block);
        if (world < 0)
        {
            return L"";
        }

        std::wstring name = gMapManager.GetMapName(world);
        if (Board::Blocks[block].isKalima)
        {
            const int level = world == WD_24HELLAS_7 ? 7 : world - WD_24HELLAS + 1;
            name += L" " + std::to_wstring(level);
        }

        return name;
    }

    void RenderProgress(const BoardView::State& state)
    {
        // The bonus is on top as long as it hasn't been done, with the next quest of the chain below it.
        const bool isBonusOpen = Board::IsBonus(state.quests[0]);
        const DWORD next = isBonusOpen && state.questCount > 1 ? state.quests[1] : state.quests[0];
        const Board::Progress progress = Board::ProgressAt(next, static_cast<int>(CharacterAttribute->Resets), isBonusOpen);
        RenderCount(state.window, StageBoxY, MapNameOfBlock(progress.block).c_str(), progress.doneInBlock, progress.inBlock);
        RenderCount(state.window, TotalBoxY, I18N::Game::QuestBoardDone, progress.done, progress.total);
    }

    void RenderScrollIcon(const POINT& window, const Rect& row, bool isNext, bool isTaken)
    {
        const GLuint image = isTaken ? CNewUIMyQuestInfoWindow::IMAGE_MYQUEST_BTN_GIVE_UP : CNewUIMyQuestInfoWindow::IMAGE_MYQUEST_BTN_OPEN;
        Art::Image(window, image, { row.x + RowIconLeft, row.y + 3, 17, 14 }, 0.f, isNext ? 0.f : ScrollIconStateHeight,
            ScrollIconWidth, ScrollIconStateHeight);
    }

    // "Ongoing" or "Complete" at the right end of the row of a quest which has been taken.
    void RenderRowState(const POINT& window, const Rect& row, DWORD quest)
    {
        g_pRenderText->SetFont(g_hFontBold);
        const bool complete = Board::IsComplete(quest);
        complete ? Art::GoodText() : Art::GoldText();
        g_pRenderText->RenderText(window.x + row.x + row.width - RowStateWidth - RowStateInset, window.y + row.y + RowTextY,
            complete ? I18N::Game::QuestStatusComplete : I18N::Game::QuestStatusOngoing, RowStateWidth, 0, RT3_SORT_RIGHT);
    }

    // One row of the list; only the next quest of the chain and the bonus can be taken, so they look like buttons.
    void RenderRow(const BoardView::State& state, int entry, int row)
    {
        const Rect rect = Board::RowRect(row);
        const DWORD quest = state.quests[entry];
        const bool isBonus = Board::IsBonus(quest);
        const bool isNext = entry == 0 || (entry == 1 && Board::IsBonus(state.quests[0]));
        const bool isTaken = isNext && (Board::IsRunning(quest) || Board::IsComplete(quest));
        if (isNext)
        {
            Art::ListButtonFace(state.window, rect);
        }
        else if (row + 1 < Board::RowsPerPage)
        {
            Art::Image(state.window, CNewUIOptionWindow::IMAGE_OPTION_LINE, { rect.x + 3, rect.y + rect.height, rect.width - 6, 1 },
                0.f, 0.f, 154.f, 2.f);
        }

        RenderScrollIcon(state.window, rect, isNext, isTaken);

        std::wstring title = TitleOf(quest);
        if (isTaken && title.size() > LongestTitleBesideState)
        {
            title = title.substr(0, LongestTitleBesideState - 2) + L"...";
        }

        wchar_t text[64];
        if (isBonus)
        {
            ::mu_swprintf(text, L"%ls", title.c_str());
        }
        else
        {
            ::mu_swprintf(text, L"%d. %ls", Board::InBlock(quest) + 1, title.c_str());
        }

        g_pRenderText->SetFont(isNext ? g_hFontBold : g_hFont);
        isNext ? Art::BrightText() : Art::QuietText();
        g_pRenderText->RenderText(state.window.x + rect.x + RowTextLeft, state.window.y + rect.y + RowTextY, text,
            isTaken ? RowTextWidth - RowStateWidth : RowTextWidth, 0, RT3_SORT_LEFT);
        if (isTaken)
        {
            RenderRowState(state.window, rect, quest);
        }
    }

    void RenderList(const BoardView::State& state)
    {
        Art::Table(state.window, Board::ListRect());
        const int first = Board::FirstEntryOnPage(state.page);
        for (int row = 0; row < Board::RowsPerPage && first + row < state.questCount; ++row)
        {
            RenderRow(state, first + row, row);
        }
    }

    // Both arrows are always shown; the one which leads nowhere is dark.
    void RenderPageButton(const POINT& window, const Rect& rect, GLuint arrow, bool enabled)
    {
        const Art::Face face = !enabled ? Art::Face::Off : (Art::IsHovered(window, rect) ? Art::Face::Over : Art::Face::Normal);
        Art::SmallButtonFace(window, rect, face);
        Art::Image(window, arrow,
            { rect.x + (rect.width - ArrowDrawWidth) / 2, rect.y + (rect.height - ArrowDrawHeight) / 2, ArrowDrawWidth, ArrowDrawHeight },
            0.f, enabled ? 0.f : ArrowStateHeight, ArrowWidth, ArrowStateHeight);
    }

    void RenderPaging(const BoardView::State& state)
    {
        const int pages = Board::PageCount(state.questCount);
        RenderPageButton(state.window, Board::PreviousPageRect(), CNewUIQuestProgress::IMAGE_QP_BTN_L, state.page > 0);
        RenderPageButton(state.window, Board::NextPageRect(), CNewUIQuestProgress::IMAGE_QP_BTN_R, state.page + 1 < pages);

        wchar_t text[32];
        ::mu_swprintf(text, I18N::Game::QuestBoardPage, state.page + 1, pages);
        g_pRenderText->SetFont(g_hFont);
        Art::PlainText();
        Art::Centered(state.window, PageLabelY, text);
    }

}

void UI::Quests::BoardView::Render(const State& state)
{
    g_pRenderText->SetBgColor(0);
    RenderHeader(state);

    if (state.questCount == 0)
    {
        Art::PlainText();
        Art::Centered(state.window, StageBoxY, I18N::Game::QuestBoardNothing);
    }
    else if (state.questCount > 0) // below zero while the list is on its way
    {
        RenderProgress(state);
        RenderList(state);
        RenderPaging(state);
    }

    Art::MediumButton(state.window, Board::FarewellRect(), I18N::Game::QuestBoardFarewell);
}
