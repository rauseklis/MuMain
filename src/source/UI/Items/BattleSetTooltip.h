#pragma once

namespace UI::Items
{
// Appends the full set options of a Battle armor piece to the item tooltip, in yellow, with the number of
// worn pieces. Returns the next free tooltip line; unchanged for other items.
int AppendBattleSetOptions(int itemType, int textNum);
} // namespace UI::Items
