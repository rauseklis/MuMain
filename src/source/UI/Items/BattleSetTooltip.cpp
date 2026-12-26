#include "stdafx.h"

#include "UI/Items/BattleSetTooltip.h"

#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInventory.h"
#include "GameLogic/Items/BattleSet.h"
#include "I18N/All.h"

namespace BattleSet = GameLogic::Items::BattleSet;

namespace
{
    int CountWornPieces(int number)
    {
        int count = 0;
        for (int slot = EQUIPMENT_HELM; slot <= EQUIPMENT_BOOTS; ++slot)
        {
            const ITEM& worn = CharacterMachine->Equipment[slot];
            if (worn.Durability > 0 && BattleSet::IsBattlePiece(worn.Type, MAX_ITEM_INDEX)
                && worn.Type % MAX_ITEM_INDEX == number)
            {
                ++count;
            }
        }

        return count;
    }

    void AppendLine(const wchar_t* text, int color, int& textNum, bool bold)
    {
        mu_swprintf(TextList[textNum], L"%ls", text);
        TextListColor[textNum] = color;
        TextBold[textNum] = bold;
        ++textNum;
    }

    void AppendSpacer(int& textNum)
    {
        mu_swprintf(TextList[textNum], L"\n");
        ++textNum;
    }
}

namespace UI::Items
{
    int AppendBattleSetOptions(int itemType, int textNum)
    {
        if (!BattleSet::IsBattlePiece(itemType, MAX_ITEM_INDEX))
        {
            return textNum;
        }

        wchar_t heading[100];
        const int worn = CountWornPieces(itemType % MAX_ITEM_INDEX);
        const int pieces = BattleSet::GetPieceCount(itemType, MAX_ITEM_INDEX);
        // Like the ancient set options: faded until the set is complete.
        const int optionColor = worn >= pieces ? TEXT_COLOR_YELLOW : TEXT_COLOR_GRAY;

        mu_swprintf(heading, L"%ls (%d/%d)", I18N::Game::BattleSetOptions,
            worn, pieces);

        AppendSpacer(textNum);
        AppendLine(heading, TEXT_COLOR_YELLOW, textNum, true);
        AppendSpacer(textNum);
        const wchar_t* options[] = {
            I18N::Game::BattleSetStripBuff, I18N::Game::BattleSetEmeraldSoul, I18N::Game::BattleSetAdaptiveArmor,
            I18N::Game::BattleSetCriticalGuard, I18N::Game::BattleSetShieldAndAbility};
        for (const wchar_t* option : options)
        {
            AppendLine(option, optionColor, textNum, false);
        }

        AppendSpacer(textNum);
        return textNum;
    }
}
