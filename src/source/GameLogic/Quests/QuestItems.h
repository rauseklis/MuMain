#pragma once

#include <cstdint>
#include <map>
#include <string>

// What the server says about the story chain: its quest items, how many are asked for and the Honour Points.
namespace GameLogic::Quests::Items
{
inline constexpr int TypesPerGroup = 512;

constexpr int ItemType(int group, int number)
{
    return group * TypesPerGroup + number;
}

inline constexpr int FirstStoryItemNumber = 200;
inline constexpr int StoryItemCount = 160; // eight gather quests in each of the twenty chapters

// The items which the gather quests of the story chain ask for.
constexpr bool IsStoryItem(int type)
{
    return type >= ItemType(14, FirstStoryItemNumber) &&
           type < ItemType(14, FirstStoryItemNumber + StoryItemCount);
}

// "1/3" on a quest item. A single item carries no count, and without a goal only the count is shown.
inline std::wstring CountLabel(int carried, int required)
{
    const std::wstring count = std::to_wstring(carried > 0 ? carried : 1);
    return required > 0 ? count + L"/" + std::to_wstring(required) : count;
}

// C1 08 F6 31 [points, 4 bytes little endian]
inline std::uint32_t ReadHonorPoints(const std::uint8_t* message, int size)
{
    if (size < 8)
        return 0;

    return static_cast<std::uint32_t>(message[4]) | (static_cast<std::uint32_t>(message[5]) << 8) |
           (static_cast<std::uint32_t>(message[6]) << 16) | (static_cast<std::uint32_t>(message[7]) << 24);
}

// C1 [size] F6 32 [count] then per item [group] [number lo] [number hi] [required]. Returns item type to amount.
inline std::map<int, int> ReadGoals(const std::uint8_t* message, int size)
{
    std::map<int, int> goals;
    if (size < 5)
        return goals;

    for (int i = 0; i < message[4] && 5 + (i * 4) + 3 < size; ++i)
    {
        const std::uint8_t* entry = message + 5 + (i * 4);
        goals[ItemType(entry[0], entry[1] | (entry[2] << 8))] = entry[3];
    }

    return goals;
}
} // namespace GameLogic::Quests::Items
