#pragma once

#include <string>

#include "UI/NewUI/Quests/QuestBoard.h"

// The screen of one quest of the Quest Master: its state, where things are and what a click hits.
namespace UI::Quests::Detail
{
inline constexpr int MaximumObjectives = 2;
inline constexpr int MaximumItemRewards = 2;
inline constexpr int ObjectiveHeight = 26;
inline constexpr int RewardHeight = 15;
inline constexpr int ItemRewardHeight = 26;
inline constexpr int TableHeaderHeight = 20;

enum class Status
{
    Available,
    Ongoing,
    Complete,
};

enum class Target
{
    None,
    Accept,
    Claim,
    Back,
};

constexpr Status StatusOf(std::uint32_t questIndex, bool objectivesMet)
{
    if (!Board::IsRunning(questIndex) && !Board::IsComplete(questIndex))
        return Status::Available;
    return objectivesMet ? Status::Complete : Status::Ongoing;
}

// Story quests ask for an event of a level or a harder one; level 0 and 1 mean any.
inline std::wstring EventText(const wchar_t* eventName, int level)
{
    std::wstring text = std::wstring(L"Win ") + eventName;
    if (level > 1)
    {
        text += L" " + std::to_wstring(level) + L"+";
    }

    return text;
}

// The same goal as one line of the quest log, with how far it is.
inline std::wstring EventProgressText(const wchar_t* eventName, int level, unsigned long current,
                                      unsigned long required)
{
    return EventText(eventName, level) + L": " + std::to_wstring(current < required ? current : required) + L"/" +
           std::to_wstring(required);
}

constexpr bool IsMet(unsigned long current, unsigned long required)
{
    return current >= required;
}

constexpr Board::Rect ActionRect()
{
    return {21, 350, 148, 26};
}

constexpr Board::Rect BackRect()
{
    return {41, 385, 108, 26};
}

constexpr Board::Rect ObjectivesRect(int objectives)
{
    return {12, 150, 166, TableHeaderHeight + objectives * ObjectiveHeight + 3};
}

constexpr Board::Rect RewardsRect(int objectives, int values, int items)
{
    const Board::Rect above = ObjectivesRect(objectives);
    return {12, above.y + above.height + 3, 166,
            TableHeaderHeight + values * RewardHeight + items * ItemRewardHeight + 5};
}

inline Target HitTest(Status status, int x, int y)
{
    if (BackRect().Contains(x, y))
        return Target::Back;
    if (status == Status::Ongoing || !ActionRect().Contains(x, y))
        return Target::None;
    return status == Status::Available ? Target::Accept : Target::Claim;
}

// 1270900 -> "1,270,900"
inline std::wstring Grouped(unsigned long long value)
{
    std::wstring text = std::to_wstring(value);
    for (int position = static_cast<int>(text.size()) - 3; position > 0; position -= 3)
    {
        text.insert(static_cast<size_t>(position), 1, L',');
    }

    return text;
}
} // namespace UI::Quests::Detail
