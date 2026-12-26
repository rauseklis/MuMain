#pragma once

#include <algorithm>
#include <array>
#include <cstdint>

// The layout of the Quest Master's quest list: where things are and what a click hits.
// All positions are relative to the window, in the 640x480 reference space.
namespace UI::Quests::Board
{
inline constexpr int QuestMasterNpc = 385;
inline constexpr int ChainGroup = 102; // the story chain, the only one he offers
inline constexpr int QuestsPerChapter = 50;
inline constexpr int ChainLength = 1000;
inline constexpr int EventGroup = 103; // the event quests, apart from the chain
inline constexpr int EventLength = 16;
inline constexpr int RowsPerPage = 9;

// A quest of a chain uses three numbers: offered, running and refused.
inline constexpr int NumbersPerQuest = 3;
inline constexpr int RunningNumber = 1;
inline constexpr int CompleteNumber = 2; // only used by the quest list: running and ready to be handed in

enum class Target
{
    None,
    FirstRow,
    PreviousPage,
    NextPage,
    Farewell,
    ChainTab,
    EventsTab,
};

// The window shows one line of quests at a time.
enum class Tab
{
    Chain,
    Events,
};

struct Rect
{
    int x;
    int y;
    int width;
    int height;

    constexpr bool Contains(int px, int py) const
    {
        return px >= x && px < x + width && py >= y && py < y + height;
    }
};

// The chain up to the next quest of the character.
struct Progress
{
    int chapter;
    int doneInChapter;
    int done;
};

constexpr int NumberOf(std::uint32_t questIndex)
{
    return static_cast<int>(questIndex & 0xFFFF);
}

constexpr bool IsRunning(std::uint32_t questIndex)
{
    return NumberOf(questIndex) % NumbersPerQuest == RunningNumber;
}

constexpr bool IsComplete(std::uint32_t questIndex)
{
    return NumberOf(questIndex) % NumbersPerQuest == CompleteNumber;
}

// The index under which the quest is offered and selected.
constexpr std::uint32_t StartOf(std::uint32_t questIndex)
{
    return questIndex - static_cast<std::uint32_t>(NumberOf(questIndex) % NumbersPerQuest);
}

// The place of a quest in the chain, from 1.
constexpr int PositionOf(std::uint32_t questIndex)
{
    return NumberOf(questIndex) / NumbersPerQuest + 1;
}

constexpr int PlaceInChapter(std::uint32_t questIndex)
{
    return (PositionOf(questIndex) - 1) % QuestsPerChapter + 1;
}

// The older quests use the number 0x00FF for "this quest is finished". In the story chain it's an ordinary quest.
constexpr bool IsFinishedMarker(std::uint32_t questIndex)
{
    constexpr std::uint32_t FirstQuestMasterGroup = 100;
    return NumberOf(questIndex) == 0x00FF && (questIndex >> 16) < FirstQuestMasterGroup;
}

// The list only shows the chapter which the counts above it are about. Returns the number of entries which are left.
template <typename QuestIndex> int KeepCurrentChapter(QuestIndex* quests, int count)
{
    if (count <= 0)
        return count;

    const int chapter = (PositionOf(quests[0]) - 1) / QuestsPerChapter;
    const auto end = std::remove_if(quests, quests + count, [chapter](QuestIndex quest)
                                    { return (PositionOf(quest) - 1) / QuestsPerChapter != chapter; });
    return static_cast<int>(end - quests);
}

// Leaves the quests of one tab; of the chain only the current chapter. Returns the number of entries which are left.
template <typename QuestIndex> int KeepTab(QuestIndex* quests, int count, Tab tab)
{
    if (count <= 0)
        return count;

    const auto end = std::remove_if(quests, quests + count, [tab](QuestIndex quest)
                                    { return ((quest >> 16) == EventGroup) != (tab == Tab::Events); });
    const int kept = static_cast<int>(end - quests);
    return tab == Tab::Events ? kept : KeepCurrentChapter(quests, kept);
}

// The chain is done in order, so all of it before the next quest is done.
constexpr Progress ProgressAt(std::uint32_t nextQuest)
{
    const int done = PositionOf(nextQuest) - 1;
    return {done / QuestsPerChapter + 1, done % QuestsPerChapter, done};
}

constexpr int PageCount(int questCount)
{
    return std::max(1, (questCount + RowsPerPage - 1) / RowsPerPage);
}

constexpr int FirstEntryOnPage(int page)
{
    return page * RowsPerPage;
}

constexpr Rect ListRect()
{
    return {12, 151, 166, 202};
}

constexpr Rect RowRect(int row)
{
    return {17, 156 + row * 21, 156, 20};
}

constexpr Rect PreviousPageRect()
{
    return {30, 357, 30, 18};
}

constexpr Rect NextPageRect()
{
    return {130, 357, 30, 18};
}

constexpr Rect TabRect(Tab tab)
{
    return {tab == Tab::Chain ? 19 : 97, 60, 74, 19};
}

constexpr Rect FarewellRect()
{
    return {41, 388, 108, 26};
}

// Only the next quest of the chain can be taken.
inline Target HitTest(int page, int questCount, int x, int y)
{
    if (FarewellRect().Contains(x, y))
        return Target::Farewell;
    if (TabRect(Tab::Chain).Contains(x, y))
        return Target::ChainTab;
    if (TabRect(Tab::Events).Contains(x, y))
        return Target::EventsTab;
    if (page > 0 && PreviousPageRect().Contains(x, y))
        return Target::PreviousPage;
    if (page + 1 < PageCount(questCount) && NextPageRect().Contains(x, y))
        return Target::NextPage;
    if (page == 0 && questCount > 0 && RowRect(0).Contains(x, y))
        return Target::FirstRow;
    return Target::None;
}
} // namespace UI::Quests::Board
