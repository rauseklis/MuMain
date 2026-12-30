#pragma once

#include <vector>

#include "Core/Globals/_enum.h"

class OBJECT;

// The buffs of a party member, shown as small icons beside the member's row in the party list.
namespace UI::Party::Buffs
{
// The buffs to show for this member, debuffs left out.
std::vector<eBuffState> Collect(OBJECT* member);

void Render(const std::vector<eBuffState>& buffs, int rowLeft, int rowTop);

// The buff's name, if the mouse is over one of the icons of this row.
void RenderTooltip(const std::vector<eBuffState>& buffs, int rowLeft, int rowTop);
} // namespace UI::Party::Buffs
