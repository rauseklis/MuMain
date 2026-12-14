#pragma once

#include <algorithm>
#include <array>
#include <cstdint>

// The layout of the Quest Master's quest list: where things are and what a click hits.
// All positions are relative to the window, in the 640x480 reference space.
namespace UI::Quests::Board
{
    inline constexpr int QuestMasterNpc = 385;
    inline constexpr int QuestsPerBlock = 10;
    inline constexpr int BonusGroup = 101; // the Kalima boss, which doesn't block the other quests
    inline constexpr int MaximumScaledResets = 50;
    inline constexpr int RowsPerPage = 9;

    // A quest of a chain uses three numbers: offered, running and refused.
    inline constexpr int NumbersPerQuest = 3;
    inline constexpr int RunningNumber = 1;
    inline constexpr int CompleteNumber = 2; // only used by the quest list: running and ready to be handed in

    enum class Target
    {
        None,
        FirstRow,
        SecondRow,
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

    // Ten quests on one map, offered from one reset to another. The server knows the same blocks in the same order.
    struct Block
    {
        int world;
        int minimumResets;
        int maximumResets;
        bool isKalima;
    };

    inline constexpr std::array<Block, 23> Blocks = { {
        { 2, 0, 50, false }, { 1, 0, 50, false }, { 7, 0, 50, false }, { 4, 0, 50, false }, { 24, 0, 0, true },
        { 8, 0, 0, false }, { 25, 1, 1, true }, { 8, 1, 50, false }, { 26, 2, 2, true }, { 27, 3, 3, true },
        { 10, 2, 3, false }, { 28, 4, 4, true }, { 10, 4, 50, false }, { 29, 5, 5, true }, { 33, 5, 5, false },
        { 36, 6, 50, true }, { 33, 6, 50, false }, { 37, 7, 50, false }, { 38, 8, 50, false }, { 80, 9, 50, false },
        { 56, 10, 50, false }, { 63, 20, 50, false }, { 57, 20, 50, false },
    } };

    // The progress through the set of the character's resets: its chain and the bonus quest of its Kalima.
    struct Progress
    {
        int done;
        int total;
        int block; // of the next quest
        int doneInBlock;
        int inBlock;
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

    constexpr bool IsBonus(std::uint32_t questIndex)
    {
        return static_cast<int>(questIndex >> 16) == BonusGroup;
    }

    constexpr int BlockOf(std::uint32_t questIndex)
    {
        return NumberOf(questIndex) / NumbersPerQuest / QuestsPerBlock;
    }

    constexpr int InBlock(std::uint32_t questIndex)
    {
        return NumberOf(questIndex) / NumbersPerQuest % QuestsPerBlock;
    }

    constexpr int WorldOfBlock(int block)
    {
        return block >= 0 && block < static_cast<int>(Blocks.size()) ? Blocks[block].world : -1;
    }

    // The server lists the next quest of the chain first and an open bonus second; the list shows the bonus on top.
    template <typename QuestIndex>
    void PutBonusFirst(QuestIndex* quests, int count)
    {
        if (count > 1 && IsBonus(quests[1]))
        {
            std::swap(quests[0], quests[1]);
        }
    }

    // The list only shows the map which the counts above it are about: the bonus and the quests of the map of the
    // next quest of the chain. Returns the number of entries which are left.
    template <typename QuestIndex>
    int KeepCurrentMap(QuestIndex* quests, int count)
    {
        const int next = count > 1 && IsBonus(quests[0]) ? 1 : 0;
        if (count <= next)
            return count;

        const int block = BlockOf(quests[next]);
        const auto end = std::remove_if(quests + next, quests + count,
            [block](QuestIndex quest) { return BlockOf(quest) != block; });
        return static_cast<int>(end - quests);
    }

    // The chain is done in order, so all of it before the next quest is done. The bonus can be done at any time;
    // it's done when it isn't offered anymore. The next quest is only the bonus when the chain is complete.
    constexpr Progress ProgressAt(std::uint32_t nextQuest, int resets, bool isBonusOpen)
    {
        const int scaled = std::min(resets, MaximumScaledResets);
        Progress progress{ 0, 0, BlockOf(nextQuest), 0, 0 };
        for (int i = 0; i < static_cast<int>(Blocks.size()); ++i)
        {
            if (scaled < Blocks[i].minimumResets || scaled > Blocks[i].maximumResets)
                continue;
            const int chainQuests = Blocks[i].isKalima ? QuestsPerBlock - 1 : QuestsPerBlock;
            const int bonusDone = Blocks[i].isKalima && !isBonusOpen ? 1 : 0;
            progress.total += QuestsPerBlock;
            progress.done += bonusDone;
            if (i < progress.block)
                progress.done += chainQuests;
            if (i == progress.block)
            {
                progress.inBlock = QuestsPerBlock;
                progress.doneInBlock = InBlock(nextQuest) + bonusDone;
            }
        }

        if (IsBonus(nextQuest))
        {
            progress.done = progress.total - 1;
            progress.doneInBlock = progress.inBlock - 1;
        }
        else
        {
            progress.done += InBlock(nextQuest);
        }

        return progress;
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

    // Only the next quest of the chain can be taken, and the bonus above it.
    inline Target HitTest(int page, int questCount, std::uint32_t firstQuest, int x, int y)
    {
        if (FarewellRect().Contains(x, y))
            return Target::Farewell;
        if (page > 0 && PreviousPageRect().Contains(x, y))
            return Target::PreviousPage;
        if (page + 1 < PageCount(questCount) && NextPageRect().Contains(x, y))
            return Target::NextPage;
        if (page == 0 && questCount > 0 && RowRect(0).Contains(x, y))
            return Target::FirstRow;
        if (page == 0 && questCount > 1 && IsBonus(firstQuest) && RowRect(1).Contains(x, y))
            return Target::SecondRow;
        return Target::None;
    }
}
