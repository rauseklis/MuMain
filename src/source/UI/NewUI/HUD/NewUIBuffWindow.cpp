// NewUIBuffWindow.cpp: implementation of the CNewUIBuffWindow class.
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "I18N/All.h"

#include "UI/NewUI/HUD/NewUIBuffWindow.h"
#include "Render/Models/ZzzBMD.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Render/Textures/ZzzTexture.h"
#include "Engine/Object/ZzzInventory.h"
#include "UI/Legacy/UIControls.h"
#include "UI/NewUI/Dialogs/NewUICommonMessageBox.h"
#include "GameLogic/Items/TwoHandedWeaponBonus.h"
#include "GameLogic/Items/PlusThirteenBonus.h"
#include "GameLogic/Buffs/BuffDetails.h"
#include "GameLogic/Buffs/BuffVariants.h"
#include "UI/NewUI/HUD/BuffIcon.h"
#include "Network/Server/BuffDetailsProtocol.h"
#include "UI/NewUI/HUD/BuffTooltip.h"
#include "UI/NewUI/HUD/BuffDuration.h"
#include "Core/Text/Utf8.h"

using namespace SEASON3B;

namespace
{
using UI::Buffs::Icon::SourceHeight;
using UI::Buffs::Icon::SourceWidth;
// Size on the 640 x 480 canvas: three quarters of the artwork, so the row stays small.
const float BUFF_IMG_WIDTH = 15.0f;
const float BUFF_IMG_HEIGHT = 21.0f;
const int BUFF_MAX_LINE_COUNT = 8;
const int BUFF_IMG_SPACE = 3;
const int BUFF_ROW_WIDTH =
    BUFF_MAX_LINE_COUNT * static_cast<int>(BUFF_IMG_WIDTH) + (BUFF_MAX_LINE_COUNT - 1) * BUFF_IMG_SPACE;
const int BUFF_TOP = 15;
constexpr wchar_t TwoHandedBonusTitle[] = L"Two-handed weapon bonus";
constexpr wchar_t PhysicalBonusText[] = L"Physical damage +15%";
constexpr wchar_t WizardryBonusText[] = L"Wizardry damage +15%";
constexpr wchar_t TwoHandedBonusCondition[] = L"Active while a two-handed weapon is equipped";
constexpr wchar_t TwoHandedBonusLabel[] = L"2H";
constexpr int TwoHandedTooltipLines = 4;
constexpr wchar_t PlusThirteenTitle[] = L"+13 set bonus";
constexpr wchar_t PlusThirteenVitalityText[] = L"Vitality +100";
constexpr wchar_t PlusThirteenIgnoreDefenceText[] = L"Ignore opponent's defence +5%";
constexpr wchar_t PlusThirteenCondition[] = L"Active while a full +13 armor set of one kind is worn";
constexpr int PlusThirteenTooltipLines = 4;
constexpr wchar_t PlusThirteenWeaponTitle[] = L"+13 weapon bonus";
constexpr wchar_t PlusThirteenWeaponChanceText[] = L"6% chance of a crimson strike";
constexpr wchar_t PlusThirteenWeaponDamageText[] = L"Deals 50% more than an excellent hit";
constexpr wchar_t PlusThirteenWeaponCondition[] = L"Active while a +13 weapon is equipped";
constexpr int PlusThirteenWeaponTooltipLines = 4;
// The +13 icon atlas: two 20 x 28 icons in a 64 x 64 texture, 32 texels apart, each 4 texels in from the corner of
// its cell; the cell around an icon repeats the icon's edge pixels so filtering never blends in a neighbour.
constexpr float PlusThirteenAtlasWidth = 64.0f;
constexpr float PlusThirteenAtlasHeight = 64.0f;
constexpr float PlusThirteenCellStride = 32.0f;
constexpr float PlusThirteenCellInset = 4.0f;
constexpr int PlusThirteenSetCell = 0;
constexpr int PlusThirteenWeaponCell = 1;
};

SEASON3B::CNewUIBuffWindow::CNewUIBuffWindow()
{
    m_pNewUIMng = NULL;
    m_Pos.x = m_Pos.y = 0;
}

SEASON3B::CNewUIBuffWindow::~CNewUIBuffWindow()
{
    Release();
}

bool SEASON3B::CNewUIBuffWindow::Create(CNewUIManager* pNewUIMng, int x, int y)
{
    if (NULL == pNewUIMng)
        return false;

    m_pNewUIMng = pNewUIMng;
    m_pNewUIMng->AddUIObj(SEASON3B::INTERFACE_BUFF_WINDOW, this);

    SetPos(x, y);

    LoadImages();

    Show(true);

    return true;
}

void SEASON3B::CNewUIBuffWindow::Release()
{
    UnloadImages();

    if (m_pNewUIMng)
    {
        m_pNewUIMng->RemoveUIObj(this);
        m_pNewUIMng = NULL;
    }
}

void SEASON3B::CNewUIBuffWindow::SetPos(int x, int y)
{
    m_Pos.x = x;
    m_Pos.y = y;
}

void SEASON3B::CNewUIBuffWindow::SetPos(int /*iScreenWidth*/)
{
    // The row stays centred on the screen. It is narrower than the gap between two open panels, so it never has to
    // move aside when the inventory, character or another window opens.
    SetPos((REFERENCE_WIDTH - BUFF_ROW_WIDTH) / 2, BUFF_TOP);
}

void SEASON3B::CNewUIBuffWindow::BuffSort(std::list<eBuffState>& buffstate)
{
    OBJECT* pHeroObject = &Hero->Object;
    std::vector<eBuffState> active;

    for (int i = 0; i < g_CharacterBuffSize(pHeroObject); ++i)
    {
        const eBuffState buf = g_CharacterBuff(pHeroObject, i);
        if (!SetDisableRenderBuff(buf))
        {
            active.push_back(buf);
        }
    }

    for (const eBuffState buf : GameLogic::Buffs::KeepStrongest(active))
    {
        eBuffClass eBuffClassType = g_IsBuffClass(buf);
        if (eBuffClassType == eBuffClass_Buff)
        {
            buffstate.push_front(buf);
        }
        else if (eBuffClassType == eBuffClass_DeBuff)
        {
            buffstate.push_back(buf);
        }
    }
}

bool SEASON3B::CNewUIBuffWindow::SetDisableRenderBuff(const eBuffState& _BuffState)
{
    switch (_BuffState)
    {
#ifdef PBG_ADD_PKSYSTEM_INGAMESHOP
    case eDeBuff_MoveCommandWin:
#endif //PBG_ADD_PKSYSTEM_INGAMESHOP
    case eDeBuff_FlameStrikeDamage:
    case eDeBuff_GiganticStormDamage:
    case eDeBuff_LightningShockDamage:
    case eDeBuff_Discharge_Stamina:
        return true;
    default:
        return false;
    }
    return false;
}

bool SEASON3B::CNewUIBuffWindow::UpdateMouseEvent()
{
    float x = 0.0f, y = 0.0f;
    int buffwidthcount = 0, buffheightcount = 0;

    std::list<eBuffState> buffstate;
    BuffSort(buffstate);

    std::list<eBuffState>::iterator iter;
    for (iter = buffstate.begin(); iter != buffstate.end(); )
    {
        auto tempiter = iter;
        ++iter;
        eBuffState buff = (*tempiter);

        const POINT position = GetBuffPosition(buffheightcount * BUFF_MAX_LINE_COUNT + buffwidthcount);
        x = position.x;
        y = position.y;

        if (SEASON3B::CheckMouseIn(x, y, BUFF_IMG_WIDTH, BUFF_IMG_HEIGHT))
        {
            Network::Buffs::RequestDetails();
            if (buff == eBuff_InfinityArrow)
            {
                if (SEASON3B::IsRelease(VK_RBUTTON))
                {
                    SEASON3B::CreateMessageBox(MSGBOX_LAYOUT_CLASS(SEASON3B::CInfinityArrowCancelMsgBoxLayout));
                }
            }
            else if (buff == eBuff_SwellOfMagicPower)
            {
                if (SEASON3B::IsRelease(VK_RBUTTON))
                {
                    SEASON3B::CreateMessageBox(MSGBOX_LAYOUT_CLASS(SEASON3B::CBuffSwellOfMPCancelMsgBoxLayOut));
                }
            }

            return false;
        }

        if (++buffwidthcount >= BUFF_MAX_LINE_COUNT) {
            buffwidthcount = 0;
            ++buffheightcount;
        }
    }
    int badgeIndex = static_cast<int>(buffstate.size());
    if (HasTwoHandedBonus())
    {
        const POINT position = GetBuffPosition(badgeIndex);
        if (SEASON3B::CheckMouseIn(position.x, position.y, BUFF_IMG_WIDTH, BUFF_IMG_HEIGHT))
        {
            return false;
        }
        ++badgeIndex;
    }
    if (HasPlusThirteenSetBonus())
    {
        const POINT position = GetBuffPosition(badgeIndex);
        if (SEASON3B::CheckMouseIn(position.x, position.y, BUFF_IMG_WIDTH, BUFF_IMG_HEIGHT))
        {
            return false;
        }
        ++badgeIndex;
    }
    if (HasPlusThirteenWeaponBonus())
    {
        const POINT position = GetBuffPosition(badgeIndex);
        if (SEASON3B::CheckMouseIn(position.x, position.y, BUFF_IMG_WIDTH, BUFF_IMG_HEIGHT))
        {
            return false;
        }
    }
    return true;
}

bool SEASON3B::CNewUIBuffWindow::UpdateKeyEvent()
{
    return true;
}

bool SEASON3B::CNewUIBuffWindow::Update()
{
    const auto now = GameLogic::Buffs::BuffDetailsClock();
    OBJECT* heroObject = &Hero->Object;
    for (int index = 0; index < g_CharacterBuffSize(heroObject); ++index)
    {
        if (GameLogic::Buffs::ActiveBuffDetails().IsExpired(g_CharacterBuff(heroObject, index), now))
        {
            Network::Buffs::RequestDetails();
            break;
        }
    }
    return true;
}

bool SEASON3B::CNewUIBuffWindow::Render()
{
    EnableAlphaTest();

    RenderBuffStatus(BUFF_RENDER_ICON);

    RenderBuffStatus(BUFF_RENDER_TOOLTIP);

    DisableAlphaBlend();

    return true;
}

void SEASON3B::CNewUIBuffWindow::RenderBuffStatus(BUFF_RENDER renderstate)
{
    OBJECT* pHeroObject = &Hero->Object;

    float x = 0.0f, y = 0.0f;
    int buffwidthcount = 0, buffheightcount = 0;

    std::list<eBuffState> buffstate;
    BuffSort(buffstate);

    std::list<eBuffState>::iterator iter;
    for (iter = buffstate.begin(); iter != buffstate.end(); )
    {
        auto tempiter = iter;
        ++iter;
        eBuffState buff = (*tempiter);

        const POINT position = GetBuffPosition(buffheightcount * BUFF_MAX_LINE_COUNT + buffwidthcount);
        x = position.x;
        y = position.y;

        if (renderstate == BUFF_RENDER_ICON)
        {
            UI::Buffs::Icon::Render(buff, x, y, BUFF_IMG_WIDTH, BUFF_IMG_HEIGHT);
#ifdef _DEBUG
            int iBuffReferenceCount = g_CharacterBuffCount(pHeroObject, buff);
            RenderNumber(x + 5, y + 5, iBuffReferenceCount, 1.f);
#endif //_DEBUG
        }
        else if (renderstate == BUFF_RENDER_TOOLTIP)
        {
            // ���� ���� ������
            if (SEASON3B::CheckMouseIn(x, y, BUFF_IMG_WIDTH, BUFF_IMG_HEIGHT)) {
                float fTooltip_x = x + (BUFF_IMG_WIDTH / 2);
                float fTooltip_y = y + BUFF_IMG_WIDTH;
                eBuffClass buffclass = g_IsBuffClass(buff);
                RenderBuffTooltip(buffclass, buff, fTooltip_x, fTooltip_y);
            }
        }

        if (++buffwidthcount >= BUFF_MAX_LINE_COUNT) {
            buffwidthcount = 0;
            ++buffheightcount;
        }
    }
    const int twoHandedIndex = static_cast<int>(buffstate.size());
    RenderTwoHandedBonus(renderstate, twoHandedIndex);
    const int setIndex = twoHandedIndex + (HasTwoHandedBonus() ? 1 : 0);
    RenderPlusThirteenSetBonus(renderstate, setIndex);
    RenderPlusThirteenWeaponBonus(renderstate, setIndex + (HasPlusThirteenSetBonus() ? 1 : 0));
}

bool SEASON3B::CNewUIBuffWindow::HasPlusThirteenSetBonus() const
{
    return CharacterMachine && CharacterMachine->HasPlusThirteenSet();
}

bool SEASON3B::CNewUIBuffWindow::HasPlusThirteenWeaponBonus() const
{
    return CharacterMachine && CharacterMachine->HasPlusThirteenWeapon();
}

bool SEASON3B::CNewUIBuffWindow::HasTwoHandedBonus() const
{
    if (!CharacterMachine)
    {
        return false;
    }

    const ITEM& rightWeapon = CharacterMachine->Equipment[EQUIPMENT_WEAPON_RIGHT];
    const ITEM& leftWeapon = CharacterMachine->Equipment[EQUIPMENT_WEAPON_LEFT];
    if (rightWeapon.Type < ITEM_SWORD || rightWeapon.Type >= ITEM_SHIELD)
    {
        return false;
    }

    return GameLogic::Items::HasTwoHandedWeaponBonus(
        rightWeapon.Type, ItemAttribute[rightWeapon.Type].TwoHand, leftWeapon.Type);
}

POINT SEASON3B::CNewUIBuffWindow::GetBuffPosition(int index) const
{
    return {
        m_Pos.x + (index % BUFF_MAX_LINE_COUNT) * static_cast<int>(BUFF_IMG_WIDTH + BUFF_IMG_SPACE),
        m_Pos.y + (index / BUFF_MAX_LINE_COUNT) * static_cast<int>(BUFF_IMG_HEIGHT + BUFF_IMG_SPACE)
    };
}

void SEASON3B::CNewUIBuffWindow::RenderTwoHandedBonus(BUFF_RENDER renderstate, int index)
{
    if (!HasTwoHandedBonus())
    {
        return;
    }

    const wchar_t* lines[TwoHandedTooltipLines] = {TwoHandedBonusTitle, PhysicalBonusText, WizardryBonusText,
                                                   TwoHandedBonusCondition};
    RenderBonusBadge(renderstate, index, TwoHandedBonusLabel, -1, lines, TwoHandedTooltipLines);
}

void SEASON3B::CNewUIBuffWindow::RenderPlusThirteenSetBonus(BUFF_RENDER renderstate, int index)
{
    if (!HasPlusThirteenSetBonus())
    {
        return;
    }

    const wchar_t* lines[PlusThirteenTooltipLines] = {PlusThirteenTitle, PlusThirteenVitalityText,
                                                      PlusThirteenIgnoreDefenceText, PlusThirteenCondition};
    RenderBonusBadge(renderstate, index, nullptr, PlusThirteenSetCell, lines, PlusThirteenTooltipLines);
}

void SEASON3B::CNewUIBuffWindow::RenderPlusThirteenWeaponBonus(BUFF_RENDER renderstate, int index)
{
    if (!HasPlusThirteenWeaponBonus())
    {
        return;
    }

    const wchar_t* lines[PlusThirteenWeaponTooltipLines] = {PlusThirteenWeaponTitle, PlusThirteenWeaponChanceText,
                                                            PlusThirteenWeaponDamageText, PlusThirteenWeaponCondition};
    RenderBonusBadge(renderstate, index, nullptr, PlusThirteenWeaponCell, lines, PlusThirteenWeaponTooltipLines);
}

void SEASON3B::CNewUIBuffWindow::RenderBonusBadge(BUFF_RENDER renderstate, int index, const wchar_t* label,
                                                  int iconCell, const wchar_t* const* lines, int lineCount)
{
    const POINT position = GetBuffPosition(index);
    if (renderstate == BUFF_RENDER_ICON && iconCell >= 0)
    {
        const float u = (iconCell * PlusThirteenCellStride + PlusThirteenCellInset) / PlusThirteenAtlasWidth;
        const float v = PlusThirteenCellInset / PlusThirteenAtlasHeight;
        RenderBitmap(IMAGE_BUFF_PLUS13_ICONS, position.x, position.y, BUFF_IMG_WIDTH, BUFF_IMG_HEIGHT, u, v,
                     SourceWidth / PlusThirteenAtlasWidth, SourceHeight / PlusThirteenAtlasHeight);
        return;
    }

    if (renderstate == BUFF_RENDER_ICON)
    {
        UI::Buffs::Icon::Render(eBuff_Scroll_Strengthen, position.x, position.y, BUFF_IMG_WIDTH, BUFF_IMG_HEIGHT);
        const DWORD textColor = g_pRenderText->GetTextColor();
        const DWORD backgroundColor = g_pRenderText->GetBgColor();
        g_pRenderText->SetFont(g_hFontBold);
        g_pRenderText->SetTextColor(255, 255, 255, 255);
        g_pRenderText->SetBgColor(0, 0, 0, 180);
        g_pRenderText->RenderText(position.x, position.y + BUFF_IMG_HEIGHT / 2, label, BUFF_IMG_WIDTH, 0,
                                  RT3_SORT_CENTER);
        g_pRenderText->SetTextColor(textColor);
        g_pRenderText->SetBgColor(backgroundColor);
        g_pRenderText->SetFont(g_hFont);
        return;
    }

    if (!SEASON3B::CheckMouseIn(position.x, position.y, BUFF_IMG_WIDTH, BUFF_IMG_HEIGHT))
    {
        return;
    }

    // The same tooltip as every other buff: ornamented frame, blue title, rule, plain text, at the same anchor.
    int count = 0;
    for (int line = 0; line < lineCount; ++line)
    {
        UI::Buffs::Tooltip::Append(lines[line], line == 0 ? TEXT_COLOR_BLUE : TEXT_COLOR_WHITE, line == 0, count);
        if (line == 0)
        {
            UI::Buffs::Tooltip::AppendDivider(count);
        }
    }
    UI::Buffs::Tooltip::Render(position.x + BUFF_IMG_WIDTH / 2, position.y + BUFF_IMG_WIDTH, count,
                               IMAGE_BUFF_TOOLTIP_ORNAMENTS, false, true);
}

void SEASON3B::CNewUIBuffWindow::RenderBuffTooltip(eBuffClass& eBuffClassType, eBuffState& eBuffType, float x, float y)
{
    int count = 0;
    auto info = g_BuffInfo(eBuffType);
    if (info.s_BuffName[0] == L'\0')
    {
        info = g_BuffInfo(GameLogic::Buffs::PlainVariant(eBuffType));
    }
    UI::Buffs::Tooltip::Append(info.s_BuffName, TEXT_COLOR_BLUE, true, count);
    UI::Buffs::Tooltip::AppendDivider(count);
    const auto* details = GameLogic::Buffs::ActiveBuffDetails().Find(eBuffType);
    if (details)
    {
        for (const auto& line : details->lines)
        {
            UI::Buffs::Tooltip::Append(Core::Text::FromUtf8(line.text),
                line.penalty ? TEXT_COLOR_RED : TEXT_COLOR_WHITE, false, count);
        }
        if (details->lines.empty())
        {
            for (const auto& line : info.s_BuffDescriptlist)
            {
                UI::Buffs::Tooltip::Append(line, TEXT_COLOR_WHITE, false, count);
            }
        }
        UI::Buffs::Tooltip::Append(UI::Buffs::FormatDuration(details->expiresAt, GameLogic::Buffs::BuffDetailsClock()),
            TEXT_COLOR_PURPLE, false, count);
    }
    else
    {
        for (const auto& line : info.s_BuffDescriptlist)
        {
            UI::Buffs::Tooltip::Append(line, TEXT_COLOR_WHITE, false, count);
        }
        std::wstring bufftime;
        g_BuffStringTime(eBuffType, bufftime);
        UI::Buffs::Tooltip::Append(bufftime, TEXT_COLOR_PURPLE, false, count);
    }
    UI::Buffs::Tooltip::Render(x, y, count, IMAGE_BUFF_TOOLTIP_ORNAMENTS, false, true);
}

float SEASON3B::CNewUIBuffWindow::GetLayerDepth()	//. 5.3f
{
    return 0.95f;
}

void SEASON3B::CNewUIBuffWindow::OpenningProcess()
{
}

void SEASON3B::CNewUIBuffWindow::ClosingProcess()
{
}

void SEASON3B::CNewUIBuffWindow::LoadImages()
{
    LoadBitmap(L"Interface\\BuffDetails\\newui_statusicon.jpg", IMAGE_BUFF_STATUS, GL_LINEAR);
    LoadBitmap(L"Interface\\BuffDetails\\newui_statusicon2.jpg", IMAGE_BUFF_STATUS2, GL_LINEAR);
    LoadBitmap(L"Interface\\BuffDetails\\newui_statusicon3.jpg", IMAGE_BUFF_STATUS3, GL_LINEAR);
    LoadBitmap(L"Interface\\BuffDetails\\tooltip_ornaments.tga", IMAGE_BUFF_TOOLTIP_ORNAMENTS, GL_LINEAR);
    LoadBitmap(L"Interface\\BuffDetails\\plus13_icons.tga", IMAGE_BUFF_PLUS13_ICONS, GL_LINEAR);
}

void SEASON3B::CNewUIBuffWindow::UnloadImages()
{
    DeleteBitmap(IMAGE_BUFF_PLUS13_ICONS);
    DeleteBitmap(IMAGE_BUFF_TOOLTIP_ORNAMENTS);
    DeleteBitmap(IMAGE_BUFF_STATUS3);
    DeleteBitmap(IMAGE_BUFF_STATUS2);
    DeleteBitmap(IMAGE_BUFF_STATUS);
}
