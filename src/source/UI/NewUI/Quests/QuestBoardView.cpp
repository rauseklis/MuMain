#include "stdafx.h"
#include "UI/NewUI/Quests/QuestBoardView.h"

#include "GameLogic/Quests/QuestMng.h"
#include "I18N/All.h"
#include "UI/NewUI/NewUISystem.h"
#include "UI/NewUI/Quests/QuestArt.h"

using namespace SEASON3B;
using namespace UI::Quests;
using Board::Rect;

namespace
{
constexpr int ChapterY = 46;
constexpr int DividerY = 55;
constexpr int HonorBoxY = 83;
constexpr int TabTextY = 5;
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

}

// The chain and the event quests each have a tab.
void RenderTab(const BoardView::State& state, Board::Tab tab, const wchar_t* label)
{
    const Rect rect = Board::TabRect(tab);
    const bool selected = state.tab == tab;
    Art::SmallButtonFace(state.window, rect,
                         selected || Art::IsHovered(state.window, rect) ? Art::Face::Over : Art::Face::Normal);
    g_pRenderText->SetFont(g_hFontBold);
    selected ? Art::BrightText() : Art::QuietText();
    g_pRenderText->RenderText(state.window.x + rect.x, state.window.y + rect.y + TabTextY, label, rect.width, 0,
                              RT3_SORT_CENTER);
}

void RenderCount(const POINT& window, int y, const wchar_t* label, int done, int total)
{
    wchar_t value[32];
    ::mu_swprintf(value, I18N::Game::QuestBoardCount, done, total);
    Art::ValueBox(window, y, label, value, Art::PlainText);
}

void RenderProgress(const BoardView::State& state)
{
    const Board::Progress progress = Board::ProgressAt(state.quests[0]);
    if (state.tab == Board::Tab::Events)
    {
        RenderCount(state.window, StageBoxY, I18N::Game::QuestBoardTabEvents, progress.done, Board::EventLength);
        return;
    }

    wchar_t chapter[32];
    ::mu_swprintf(chapter, I18N::Game::QuestBoardStage, progress.chapter);
    RenderCount(state.window, StageBoxY, chapter, progress.doneInChapter, Board::QuestsPerChapter);
    RenderCount(state.window, TotalBoxY, I18N::Game::QuestBoardDone, progress.done, Board::ChainLength);
}

// What the character can spend at Roland.
void RenderHonor(const POINT& window)
{
    wchar_t value[32];
    ::mu_swprintf(value, L"%u", g_QuestMng.GetHonorPoints());
    Art::ValueBox(window, HonorBoxY, I18N::Game::QuestRewardHonorPoints, value, Art::GoldText);
}

void RenderScrollIcon(const POINT& window, const Rect& row, bool isNext, bool isTaken)
{
    const GLuint image =
        isTaken ? CNewUIMyQuestInfoWindow::IMAGE_MYQUEST_BTN_GIVE_UP : CNewUIMyQuestInfoWindow::IMAGE_MYQUEST_BTN_OPEN;
    Art::Image(window, image, {row.x + RowIconLeft, row.y + 3, 17, 14}, 0.f, isNext ? 0.f : ScrollIconStateHeight,
               ScrollIconWidth, ScrollIconStateHeight);
}

// "Ongoing" or "Complete" at the right end of the row of a quest which has been taken.
void RenderRowState(const POINT& window, const Rect& row, DWORD quest)
{
    g_pRenderText->SetFont(g_hFontBold);
    const bool complete = Board::IsComplete(quest);
    complete ? Art::GoodText() : Art::GoldText();
    g_pRenderText->RenderText(window.x + row.x + row.width - RowStateWidth - RowStateInset, window.y + row.y + RowTextY,
                              complete ? I18N::Game::QuestStatusComplete : I18N::Game::QuestStatusOngoing,
                              RowStateWidth, 0, RT3_SORT_RIGHT);
}

// One row of the list; only the next quest of the chain can be taken, so it looks like a button.
void RenderRow(const BoardView::State& state, int entry, int row)
{
    const Rect rect = Board::RowRect(row);
    const DWORD quest = state.quests[entry];
    const bool isNext = entry == 0;
    const bool isTaken = isNext && (Board::IsRunning(quest) || Board::IsComplete(quest));
    if (isNext)
    {
        Art::ListButtonFace(state.window, rect);
    }
    else if (row + 1 < Board::RowsPerPage)
    {
        Art::Image(state.window, CNewUIOptionWindow::IMAGE_OPTION_LINE,
                   {rect.x + 3, rect.y + rect.height, rect.width - 6, 1}, 0.f, 0.f, 154.f, 2.f);
    }

    RenderScrollIcon(state.window, rect, isNext, isTaken);

    std::wstring title = TitleOf(quest);
    if (isTaken && title.size() > LongestTitleBesideState)
    {
        title.replace(LongestTitleBesideState - 2, std::wstring::npos, L"...");
    }

    wchar_t text[64];
    ::mu_swprintf(text, L"%d. %ls", Board::PlaceInChapter(quest), title.c_str());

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
    const Art::Face face =
        !enabled ? Art::Face::Off : (Art::IsHovered(window, rect) ? Art::Face::Over : Art::Face::Normal);
    Art::SmallButtonFace(window, rect, face);
    Art::Image(window, arrow,
               {rect.x + (rect.width - ArrowDrawWidth) / 2, rect.y + (rect.height - ArrowDrawHeight) / 2,
                ArrowDrawWidth, ArrowDrawHeight},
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

} // namespace

void UI::Quests::BoardView::Render(const State& state)
{
    g_pRenderText->SetBgColor(0);
    RenderHeader(state);
    RenderTab(state, Board::Tab::Chain, I18N::Game::QuestBoardTabChain);
    RenderTab(state, Board::Tab::Events, I18N::Game::QuestBoardTabEvents);
    RenderHonor(state.window);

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
