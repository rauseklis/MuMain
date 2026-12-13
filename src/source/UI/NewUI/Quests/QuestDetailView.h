#pragma once

#include <array>

#include "UI/NewUI/Quests/QuestDetail.h"

// Draws the screen of one quest of the Quest Master.
namespace UI::Quests::DetailView
{
    struct State
    {
        DWORD quest; // the offered, running or ready quest
        POINT window;
    };

    // An item among the rewards, which the window draws as a 3D model into its slot.
    struct ItemSlot
    {
        const ITEM* item; // nullptr if there is none
        Board::Rect slot; // relative to the window
    };

    using ItemSlots = std::array<ItemSlot, Detail::MaximumItemRewards>;

    ItemSlots Render(const State& state);
    Detail::Status StatusOf(DWORD quest);
}
