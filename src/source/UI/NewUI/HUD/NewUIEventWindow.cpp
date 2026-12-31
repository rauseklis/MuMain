//////////////////////////////////////////////////////////////////////
// NewUIEventWindow.cpp: implementation of the CNewUIEventWindow class.
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "UI/NewUI/HUD/NewUIEventWindow.h"
#include "UI/NewUI/NewUISystem.h"
#include "Render/Textures/ZzzOpenglUtil.h"
#include "UI/Legacy/UIControls.h"
#include "Audio/DSPlaySound.h"
#include "I18N/All.h"
#include "UI/NewUI/Dialogs/NewUIMessageBox.h"
#include "UI/NewUI/Inventory/NewUIMyInventory.h"

using namespace SEASON3B;

namespace
{
// Same size and frame art as the character (C) and inventory (V) panels.
constexpr int kWindowWidth = 190;
constexpr int kWindowHeight = 429;
constexpr int kTitleY = 13;
constexpr int kClockY = 45; // below the frame line of the title area
constexpr int kListTop = 64;
constexpr int kRowHeight = 16;
constexpr int kRowsPerPage = 20;
constexpr int kListLeft = 12;
constexpr int kListWidth = 166;
constexpr int kPagerY = 390;
constexpr int kPagerButtonWidth = 20;
constexpr int kPagerButtonHeight = 14;
constexpr int kPreviousLeft = 55;
constexpr int kNextLeft = 115;
constexpr unsigned int kSecondsPerDay = 86400u;

void FormatWait(unsigned int totalSeconds, wchar_t* out)
{
    const unsigned int days = totalSeconds / kSecondsPerDay;
    const unsigned int hours = (totalSeconds % kSecondsPerDay) / 3600u;
    const unsigned int minutes = (totalSeconds % 3600u) / 60u;
    if (days > 0)
        wsprintf(out, L"%ud %uh %um %us", days, hours, minutes, totalSeconds % 60u);
    else // without "0d" the long event names don't run into the countdown
        wsprintf(out, L"%uh %um %us", hours, minutes, totalSeconds % 60u);
}

void SetYellowText()
{
    g_pRenderText->SetTextColor(255, 204, 26, 255);
}
} // namespace

CNewUIEventWindow::CNewUIEventWindow()
{
    m_pNewUIMng = NULL;
    m_Pos.x = m_Pos.y = 0;
    m_page = 0;
    m_serverSecondsOfDay = 0;
    m_receiveTick = 0;
}

CNewUIEventWindow::~CNewUIEventWindow()
{
    Release();
}

bool SEASON3B::CNewUIEventWindow::Create(CNewUIManager* pNewUIMng, int x, int y)
{
    if (NULL == pNewUIMng)
        return false;

    m_pNewUIMng = pNewUIMng;
    m_pNewUIMng->AddUIObj(SEASON3B::INTERFACE_EVENTWINDOW, this);
    m_Pos.x = x;
    m_Pos.y = y;
    Show(false);
    return true;
}

void SEASON3B::CNewUIEventWindow::Release()
{
    if (m_pNewUIMng)
    {
        m_pNewUIMng->RemoveUIObj(this);
        m_pNewUIMng = NULL;
    }
}

int SEASON3B::CNewUIEventWindow::PageCount() const
{
    const int count = static_cast<int>(m_events.size());
    return count > 0 ? (count + kRowsPerPage - 1) / kRowsPerPage : 1;
}

void SEASON3B::CNewUIEventWindow::ReceiveEntry(int index, int count, const wchar_t* name,
                                               unsigned int secondsToNextStart, bool active,
                                               unsigned int serverSecondsOfDay)
{
    // Index 0 starts a new list; a gap means a lost packet, so that list is dropped.
    if (index == 0)
        m_pending.clear();

    if (static_cast<int>(m_pending.size()) != index)
    {
        m_pending.clear();
        return;
    }

    EventEntry entry;
    entry.name = (name != NULL) ? name : L"";
    entry.secondsToNextStart = secondsToNextStart;
    entry.active = active;
    m_pending.push_back(entry);

    if (count > 0 && index == count - 1)
    {
        m_events = m_pending;
        m_pending.clear();
        m_serverSecondsOfDay = serverSecondsOfDay;
        m_receiveTick = GetTickCount();
        if (m_page >= PageCount())
            m_page = PageCount() - 1;
    }
}

void SEASON3B::CNewUIEventWindow::OpenningProcess()
{
    m_page = 0;
}

void SEASON3B::CNewUIEventWindow::ClosingProcess() {}

bool SEASON3B::CNewUIEventWindow::UpdateMouseEvent()
{
    if (g_pNewUISystem->HandleFrameCornerClose(m_Pos, SEASON3B::INTERFACE_EVENTWINDOW))
        return false;

    if (!CheckMouseIn(m_Pos.x, m_Pos.y, kWindowWidth, kWindowHeight))
        return true;

    if (SEASON3B::IsRelease(VK_LBUTTON))
    {
        const int pagerY = m_Pos.y + kPagerY;
        if (m_page > 0 && CheckMouseIn(m_Pos.x + kPreviousLeft, pagerY, kPagerButtonWidth, kPagerButtonHeight))
        {
            --m_page;
            PlayBuffer(SOUND_CLICK01);
        }
        else if (m_page + 1 < PageCount() &&
                 CheckMouseIn(m_Pos.x + kNextLeft, pagerY, kPagerButtonWidth, kPagerButtonHeight))
        {
            ++m_page;
            PlayBuffer(SOUND_CLICK01);
        }
    }

    return false; // consume the mouse over the window
}

bool SEASON3B::CNewUIEventWindow::UpdateKeyEvent()
{
    if (IsVisible() && SEASON3B::IsPress(VK_ESCAPE))
    {
        g_pNewUISystem->Hide(SEASON3B::INTERFACE_EVENTWINDOW);
        PlayBuffer(SOUND_CLICK01);
        return false;
    }
    return true;
}

bool SEASON3B::CNewUIEventWindow::Update()
{
    return true;
}

void SEASON3B::CNewUIEventWindow::RenderFrame()
{
    const float x = static_cast<float>(m_Pos.x);
    const float y = static_cast<float>(m_Pos.y);
    RenderImage(CNewUIMessageBoxMng::IMAGE_MSGBOX_BACK, x, y, 190.f, 429.f);
    RenderImage(CNewUIMyInventory::IMAGE_INVENTORY_BACK_TOP2, x, y, 190.f, 64.f);
    RenderImage(CNewUIMyInventory::IMAGE_INVENTORY_BACK_LEFT, x, y + 64.f, 21.f, 320.f);
    RenderImage(CNewUIMyInventory::IMAGE_INVENTORY_BACK_RIGHT, x + 190.f - 21.f, y + 64.f, 21.f, 320.f);
    RenderImage(CNewUIMyInventory::IMAGE_INVENTORY_BACK_BOTTOM, x, y + 429.f - 45.f, 190.f, 45.f);
}

void SEASON3B::CNewUIEventWindow::RenderList(unsigned int elapsedSeconds)
{
    const int first = m_page * kRowsPerPage;
    const int total = static_cast<int>(m_events.size());
    for (int i = first; i < total && i < first + kRowsPerPage; ++i)
    {
        const EventEntry& event = m_events[i];
        const int rowY = m_Pos.y + kListTop + (i - first) * kRowHeight;

        wchar_t label[64];
        wsprintf(label, L"%d. %s:", i + 1, event.name.c_str());
        SetYellowText();
        g_pRenderText->RenderText(m_Pos.x + kListLeft, rowY, label);

        wchar_t status[32];
        if (event.active)
        {
            g_pRenderText->SetTextColor(102, 255, 102, 255);
            wsprintf(status, L"ACTIVE");
        }
        else
        {
            FormatWait(event.secondsToNextStart > elapsedSeconds ? event.secondsToNextStart - elapsedSeconds : 0u,
                       status);
        }
        g_pRenderText->RenderText(m_Pos.x + kListLeft, rowY, status, kListWidth, 0, RT3_SORT_RIGHT);
    }
}

bool SEASON3B::CNewUIEventWindow::Render()
{
    EnableAlphaTest();
    RenderFrame();

    g_pRenderText->SetBgColor(0);
    g_pRenderText->SetFont(g_hFontBold);
    SetYellowText();
    g_pRenderText->RenderText(m_Pos.x + kWindowWidth / 2, m_Pos.y + kTitleY, L"[Event Table]", 0, 0, RT3_WRITE_CENTER);

    g_pRenderText->SetFont(g_hFont);
    if (m_events.empty())
    {
        g_pRenderText->RenderText(m_Pos.x + kWindowWidth / 2, m_Pos.y + kListTop, L"...", 0, 0, RT3_WRITE_CENTER);
    }
    else
    {
        const unsigned int elapsedSeconds = (GetTickCount() - m_receiveTick) / 1000u;
        const unsigned int now = (m_serverSecondsOfDay + elapsedSeconds) % kSecondsPerDay;
        wchar_t clock[48];
        wsprintf(clock, L"Server time: %02u:%02u:%02u", now / 3600u, (now % 3600u) / 60u, now % 60u);
        g_pRenderText->RenderText(m_Pos.x + kWindowWidth / 2, m_Pos.y + kClockY, clock, 0, 0, RT3_WRITE_CENTER);

        RenderList(elapsedSeconds);

        SetYellowText();
        wchar_t page[16];
        wsprintf(page, L"%d / %d", m_page + 1, PageCount());
        const int pagerY = m_Pos.y + kPagerY;
        g_pRenderText->RenderText(m_Pos.x + kWindowWidth / 2, pagerY, page, 0, 0, RT3_WRITE_CENTER);
        g_pRenderText->RenderText(m_Pos.x + kPreviousLeft + kPagerButtonWidth / 2, pagerY, L"<", 0, 0,
                                  RT3_WRITE_CENTER);
        g_pRenderText->RenderText(m_Pos.x + kNextLeft + kPagerButtonWidth / 2, pagerY, L">", 0, 0, RT3_WRITE_CENTER);
    }

    DisableAlphaBlend();
    return true;
}

float SEASON3B::CNewUIEventWindow::GetLayerDepth()
{
    return 4.3f;
}
