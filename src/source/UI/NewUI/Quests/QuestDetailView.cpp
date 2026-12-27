#include "stdafx.h"
#include "UI/NewUI/Quests/QuestDetailView.h"

#include "Engine/Object/ZzzInfomation.h"
#include "Engine/Object/ZzzInventory.h"
#include "GameLogic/Quests/QuestMng.h"
#include "I18N/All.h"
#include "UI/NewUI/NewUISystem.h"
#include "UI/NewUI/Quests/QuestArt.h"

using namespace SEASON3B;
using namespace UI::Quests;
using Board::Rect;

namespace
{
constexpr int TitleY = 46;
constexpr int DividerY = 56;
constexpr int StatusBoxY = 78;
constexpr int StoryY = 104;
constexpr int StoryLineHeight = 11;
constexpr int StoryLines = 4;
constexpr int StoryLineLength = 64;
constexpr int StoryPixelWidth = 152;
constexpr int TableTextLeft = 20;
constexpr int TableTextWidth = 150;
constexpr int TableTitleY = 6;
constexpr int BarHeight = 12;
constexpr int BarInset = 4;
constexpr int ReturnY = 357;
constexpr int ItemSlotSize = 22;
constexpr unsigned int BarFill = 0xFF78C832;
constexpr unsigned int SlotFill = 0xC0000000;

DWORD CurrentValue(const SQuestRequest& request)
{
#ifdef ASG_ADD_TIME_LIMIT_QUEST
    return request.m_dwCurValue;
#else
    return request.m_wCurValue;
#endif
}

bool IsEventRequest(DWORD type)
{
    switch (type)
    {
    case QUEST_REQUEST_EVENT_MAP_CLEAR_BLOOD:
    case QUEST_REQUEST_EVENT_MAP_CLEAR_CHAOS:
    case QUEST_REQUEST_EVENT_MAP_CLEAR_DEVIL:
    case QUEST_REQUEST_EVENT_MAP_CLEAR_ILLUSION:
    case QUEST_REQUEST_EVENT_MAP_CLEAR_DOPPELGANGER:
    case QUEST_REQUEST_EVENT_MAP_CLEAR_IMPERIAL_GUARDIAN:
    case QUEST_REQUEST_EVENT_MAP_CLEAR_KANTURU:
        return true;
    default:
        return false;
    }
}

// The requests of a quest which this screen knows: monsters to kill, items to collect and events to win.
bool IsObjective(DWORD type)
{
    return type == QUEST_REQUEST_MONSTER || type == QUEST_REQUEST_ITEM || IsEventRequest(type);
}

int ObjectiveCount(const SQuestRequestReward& details)
{
    int count = 0;
    for (int i = 0; i < details.m_byRequestCount && count < Detail::MaximumObjectives; ++i)
    {
        count += IsObjective(details.m_aRequest[i].m_dwType) ? 1 : 0;
    }

    return count;
}

bool AreObjectivesMet(const SQuestRequestReward* details)
{
    if (details == nullptr)
    {
        return false;
    }

    for (int i = 0; i < details->m_byRequestCount; ++i)
    {
        const SQuestRequest& request = details->m_aRequest[i];
        if (IsObjective(request.m_dwType) && !Detail::IsMet(CurrentValue(request), request.m_dwValue))
        {
            return false;
        }
    }

    return true;
}

std::wstring ObjectiveName(const SQuestRequest& request)
{
    if (request.m_dwType == QUEST_REQUEST_MONSTER)
    {
        return ::getMonsterName(request.m_wIndex);
    }

    if (request.m_dwType == QUEST_REQUEST_ITEM)
    {
        wchar_t name[128] = {};
        if (request.m_pItem != nullptr)
        {
            ::GetItemName(request.m_pItem->Type, request.m_pItem->Level, name);
        }

        return name;
    }

    return Detail::EventText(::GetQuestEventName(request.m_dwType), request.m_wIndex);
}

void RenderStory(const DetailView::State& state)
{
    const wchar_t* words = g_QuestMng.GetNPCWords(Board::StartOf(state.quest));
    if (words == nullptr)
    {
        return;
    }

    wchar_t lines[StoryLines][StoryLineLength] = {};
    g_pRenderText->SetFont(g_hFont);
    ::DivideStringByPixel(&lines[0][0], StoryLines, StoryLineLength, words, StoryPixelWidth);
    Art::PlainText();
    for (int i = 0; i < StoryLines; ++i)
    {
        Art::Centered(state.window, StoryY + i * StoryLineHeight, lines[i]);
    }
}

void RenderStatus(const POINT& window, Detail::Status status)
{
    const wchar_t* label = I18N::Game::QuestDetailStatus;
    switch (status)
    {
    case Detail::Status::Available:
        Art::ValueBox(window, StatusBoxY, label, I18N::Game::QuestStatusAvailable, Art::PlainText);
        break;
    case Detail::Status::Ongoing:
        Art::ValueBox(window, StatusBoxY, label, I18N::Game::QuestStatusOngoing, Art::GoldText);
        break;
    case Detail::Status::Complete:
        Art::ValueBox(window, StatusBoxY, label, I18N::Game::QuestStatusComplete, Art::GoodText);
        break;
    }
}

void RenderHeader(const DetailView::State& state, Detail::Status status)
{
    const wchar_t* title = g_QuestMng.GetSubject(Board::StartOf(state.quest));
    g_pRenderText->SetFont(g_hFontBold);
    Art::GoldText();
    Art::Centered(state.window, TitleY, title != nullptr ? title : L"");
    Art::Divider(state.window, DividerY);
    RenderStatus(state.window, status);
}

void RenderTableTitle(const POINT& window, const Rect& table, const wchar_t* title)
{
    Art::Table(window, table);
    g_pRenderText->SetFont(g_hFontBold);
    Art::GoldText();
    g_pRenderText->RenderText(window.x + TableTextLeft, window.y + table.y + TableTitleY, title, TableTextWidth, 0,
                              RT3_SORT_LEFT);
}

// The name and the count, with a bar below them in the black field of the stat box.
void RenderObjective(const POINT& window, int y, const SQuestRequest& request)
{
    const DWORD current = std::min<DWORD>(CurrentValue(request), request.m_dwValue);
    const bool met = current >= request.m_dwValue;

    g_pRenderText->SetFont(g_hFont);
    Art::PlainText();
    g_pRenderText->RenderText(window.x + TableTextLeft, window.y + y, ObjectiveName(request).c_str(), 0, 0,
                              RT3_SORT_LEFT);

    wchar_t count[32];
    ::mu_swprintf(count, L"%lu / %lu", current, request.m_dwValue);
    g_pRenderText->SetFont(g_hFontBold);
    met ? Art::GoodText() : Art::PlainText();
    g_pRenderText->RenderText(window.x + TableTextLeft, window.y + y, count, TableTextWidth, 0, RT3_SORT_RIGHT);

    const Rect field = {TableTextLeft, y + 12, TableTextWidth, BarHeight};
    Art::BlackField(window, field);
    if (current > 0 && request.m_dwValue > 0)
    {
        const float width = static_cast<float>(field.width - 2 * BarInset) * current / request.m_dwValue;
        ::RenderColorQuadARGB(static_cast<float>(window.x + field.x + BarInset),
                              static_cast<float>(window.y + field.y + BarInset), width,
                              static_cast<float>(field.height - 2 * BarInset), BarFill);
        ::EnableAlphaTest();
    }
}

void RenderObjectives(const DetailView::State& state, const SQuestRequestReward& details, int objectives)
{
    const Rect table = Detail::ObjectivesRect(objectives);
    RenderTableTitle(state.window, table, I18N::Game::QuestDetailObjective);

    int shown = 0;
    for (int i = 0; i < details.m_byRequestCount && shown < objectives; ++i)
    {
        if (IsObjective(details.m_aRequest[i].m_dwType))
        {
            RenderObjective(state.window, table.y + Detail::TableHeaderHeight + shown * Detail::ObjectiveHeight,
                            details.m_aRequest[i]);
            ++shown;
        }
    }
}

const wchar_t* ValueRewardName(DWORD type)
{
    switch (type)
    {
    case QUEST_REWARD_ZEN:
        return I18N::Game::QuestRewardZen;
    case QUEST_REWARD_EXP:
        return I18N::Game::QuestRewardExperience;
    case QUEST_REWARD_LEVELUP_POINTS:
        return I18N::Game::QuestRewardStatPoints;
    case QUEST_REWARD_LEVELS:
        return I18N::Game::QuestRewardLevels;
    case QUEST_REWARD_HONOR_POINTS:
        return I18N::Game::QuestRewardHonorPoints;
    default:
        return nullptr;
    }
}

void RenderValueReward(const POINT& window, int y, const wchar_t* name, DWORD value)
{
    g_pRenderText->SetFont(g_hFont);
    Art::PlainText();
    g_pRenderText->RenderText(window.x + TableTextLeft, window.y + y, name, 0, 0, RT3_SORT_LEFT);
    g_pRenderText->SetFont(g_hFontBold);
    Art::BrightText();
    g_pRenderText->RenderText(window.x + TableTextLeft, window.y + y, Detail::Grouped(value).c_str(), TableTextWidth, 0,
                              RT3_SORT_RIGHT);
    Art::Image(window, CNewUIOptionWindow::IMAGE_OPTION_LINE, {TableTextLeft, y + 12, TableTextWidth, 1}, 0.f, 0.f,
               154.f, 2.f);
}

DetailView::ItemSlot RenderItemReward(const POINT& window, int y, const ITEM* item)
{
    const Rect slot = {TableTextLeft, y + 1, ItemSlotSize, ItemSlotSize};
    ::RenderColorQuadARGB(static_cast<float>(window.x + slot.x), static_cast<float>(window.y + slot.y),
                          static_cast<float>(slot.width), static_cast<float>(slot.height), SlotFill);
    ::EnableAlphaTest();

    wchar_t name[128] = {};
    ::GetItemName(item->Type, item->Level, name);
    g_pRenderText->SetFont(g_hFontBold);
    Art::BrightText();
    g_pRenderText->RenderText(window.x + slot.x + slot.width + 5, window.y + y + 7, name, 0, 0, RT3_SORT_LEFT);
    return {item, slot};
}

DetailView::ItemSlots RenderRewards(const DetailView::State& state, const SQuestRequestReward& details, int objectives)
{
    int values = 0;
    int items = 0;
    const ITEM* rewardItems[Detail::MaximumItemRewards] = {};
    for (int i = 0; i < details.m_byGeneralRewardCount; ++i)
    {
        values += ValueRewardName(details.m_aReward[i].m_dwType) != nullptr ? 1 : 0;
        if (items < Detail::MaximumItemRewards && details.m_aReward[i].m_dwType == QUEST_REWARD_ITEM)
        {
            rewardItems[items++] = details.m_aReward[i].m_pItem;
        }
    }

    const Rect table = Detail::RewardsRect(objectives, values, items);
    RenderTableTitle(state.window, table, I18N::Game::QuestDetailRewards);

    int y = table.y + Detail::TableHeaderHeight;
    for (int i = 0; i < details.m_byGeneralRewardCount; ++i)
    {
        if (const wchar_t* name = ValueRewardName(details.m_aReward[i].m_dwType))
        {
            RenderValueReward(state.window, y, name, details.m_aReward[i].m_dwValue);
            y += Detail::RewardHeight;
        }
    }

    DetailView::ItemSlots slots = {};
    for (int i = 0; i < items; ++i)
    {
        if (rewardItems[i] != nullptr)
        {
            slots[i] = RenderItemReward(state.window, y, rewardItems[i]);
            y += Detail::ItemRewardHeight;
        }
    }

    return slots;
}

void RenderButtons(const DetailView::State& state, Detail::Status status)
{
    switch (status)
    {
    case Detail::Status::Available:
        Art::BigButton(state.window, Detail::ActionRect(), I18N::Game::QuestDetailAccept, Art::GoldText);
        break;
    case Detail::Status::Complete:
        Art::BigButton(state.window, Detail::ActionRect(), I18N::Game::QuestDetailClaim, Art::GoodText);
        break;
    case Detail::Status::Ongoing:
        g_pRenderText->SetFont(g_hFont);
        Art::QuietText();
        Art::Centered(state.window, ReturnY, I18N::Game::QuestDetailReturn);
        break;
    }

    Art::MediumButton(state.window, Detail::BackRect(), I18N::Game::QuestDetailBack);
}
} // namespace

Detail::Status UI::Quests::DetailView::StatusOf(DWORD quest)
{
    return Detail::StatusOf(quest, AreObjectivesMet(g_QuestMng.GetRequestReward(quest)));
}

UI::Quests::DetailView::ItemSlots UI::Quests::DetailView::Render(const State& state)
{
    g_pRenderText->SetBgColor(0);
    const Detail::Status status = StatusOf(state.quest);
    RenderHeader(state, status);
    RenderStory(state);

    // The requirements and rewards may still be on their way.
    ItemSlots slots = {};
    if (const SQuestRequestReward* details = g_QuestMng.GetRequestReward(state.quest))
    {
        const int objectives = ObjectiveCount(*details);
        RenderObjectives(state, *details, objectives);
        slots = RenderRewards(state, *details, objectives);
    }

    RenderButtons(state, status);
    return slots;
}
