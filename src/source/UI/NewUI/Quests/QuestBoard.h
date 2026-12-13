#pragma once

#include <algorithm>
#include <cstdint>

// The layout of the Quest Master's quest list: where things are and what a click hits.
// All positions are relative to the window, in the 640x480 reference space.
namespace UI::Quests::Board
{
    inline constexpr int QuestMasterNpc = 385;
    inline constexpr int QuestsPerStage = 10;
    inline constexpr int RowsPerPage = 9;

    // A quest of a chain uses three numbers: offered, running and refused.
    inline constexpr int NumbersPerQuest = 3;
    inline constexpr int RunningNumber = 1;
    inline constexpr int CompleteNumber = 2; // only used by the quest list: running and ready to be handed in

    enum class Target
    {
        None,
        NextQuest,
        PreviousPage,
        NextPage,
        Farewell,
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

    struct Progress
    {
        int done;
        int stage; // 1-based
        int doneInStage;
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

    // The quests are done in order, so all before the next one are done.
    constexpr Progress ProgressAt(std::uint32_t nextQuest)
    {
        const int done = NumberOf(nextQuest) / NumbersPerQuest;
        return { done, done / QuestsPerStage + 1, done % QuestsPerStage };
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
        return { 12, 151, 166, 202 };
    }

    constexpr Rect RowRect(int row)
    {
        return { 17, 156 + row * 21, 156, 20 };
    }

    constexpr Rect PreviousPageRect()
    {
        return { 30, 357, 30, 18 };
    }

    constexpr Rect NextPageRect()
    {
        return { 130, 357, 30, 18 };
    }

    constexpr Rect FarewellRect()
    {
        return { 41, 388, 108, 26 };
    }

    // Only the first quest of the list can be taken.
    inline Target HitTest(int page, int questCount, int x, int y)
    {
        if (FarewellRect().Contains(x, y))
            return Target::Farewell;
        if (page > 0 && PreviousPageRect().Contains(x, y))
            return Target::PreviousPage;
        if (page + 1 < PageCount(questCount) && NextPageRect().Contains(x, y))
            return Target::NextPage;
        if (page == 0 && questCount > 0 && RowRect(0).Contains(x, y))
            return Target::NextQuest;
        return Target::None;
    }
}
