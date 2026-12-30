#include "stdafx.h"

#include "UI/NewUI/Party/PartyBuffIcons.h"

#include "Engine/Object/ZzzInventory.h"
#include "GameLogic/Buffs/BuffVariants.h"
#include "UI/NewUI/HUD/BuffIcon.h"
#include "UI/NewUI/HUD/BuffTooltip.h"
#include "UI/NewUI/HUD/NewUIBuffWindow.h"
#include "UI/NewUI/Party/PartyBuffLayout.h"

namespace UI::Party::Buffs
{
std::vector<eBuffState> Collect(OBJECT* member)
{
    std::vector<eBuffState> active;
    for (int i = 0; i < g_CharacterBuffSize(member); ++i)
    {
        active.push_back(g_CharacterBuff(member, i));
    }

    std::vector<eBuffState> buffs;
    for (const eBuffState buff : GameLogic::Buffs::KeepStrongest(active))
    {
        if (g_IsBuffClass(buff) == eBuffClass_Buff)
        {
            buffs.push_back(buff);
        }
    }
    return buffs;
}

void Render(const std::vector<eBuffState>& buffs, int rowLeft, int rowTop)
{
    const int count = Layout::IconCount(buffs.size());
    for (int i = 0; i < count; ++i)
    {
        UI::Buffs::Icon::Render(buffs[i], Layout::IconX(rowLeft, i, count), rowTop + Layout::IconTopInset,
                                Layout::IconWidth, Layout::IconHeight);
    }
}

void RenderTooltip(const std::vector<eBuffState>& buffs, int rowLeft, int rowTop)
{
    const int count = Layout::IconCount(buffs.size());
    const int top = rowTop + Layout::IconTopInset;
    for (int i = 0; i < count; ++i)
    {
        const int left = Layout::IconX(rowLeft, i, count);
        if (!SEASON3B::CheckMouseIn(left, top, Layout::IconWidth, Layout::IconHeight))
        {
            continue;
        }

        auto info = g_BuffInfo(buffs[i]);
        if (info.s_BuffName[0] == L'\0')
        {
            info = g_BuffInfo(GameLogic::Buffs::PlainVariant(buffs[i]));
        }
        int lines = 0;
        UI::Buffs::Tooltip::Append(info.s_BuffName, TEXT_COLOR_BLUE, true, lines);
        UI::Buffs::Tooltip::Render(left + Layout::IconWidth / 2, top + Layout::IconHeight, lines,
                                   SEASON3B::CNewUIBuffWindow::IMAGE_BUFF_TOOLTIP_ORNAMENTS, false, true);
        return;
    }
}
} // namespace UI::Party::Buffs
