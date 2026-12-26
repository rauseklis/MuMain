#pragma once

#include "UI/NewUI/Quests/QuestBoard.h"

// Draws the Quest Master's quest list inside the NPC dialogue window, from the game's own interface textures.
namespace UI::Quests::BoardView
{
struct State
{
    int page;
    int questCount;
    const DWORD* quests; // the open quests in the order they are done
    POINT window;
    Board::Tab tab;
};

void Render(const State& state);
} // namespace UI::Quests::BoardView
