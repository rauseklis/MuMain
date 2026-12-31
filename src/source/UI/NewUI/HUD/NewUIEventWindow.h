// NewUIEventWindow.h: interface for the CNewUIEventWindow class.
//////////////////////////////////////////////////////////////////////
#pragma once

#include <string>
#include <vector>

#include "UI/NewUI/NewUIBase.h"
#include "UI/NewUI/NewUIManager.h"

namespace SEASON3B
{
// The in-game event window, opened with the H key. It lists the timed events with the
// time until their next start and whether they are active now. The data is pushed by the
// server (see the EventListEntry packet, C1 F5 02); between pushes the countdown runs on
// the client clock.
class CNewUIEventWindow : public CNewUIObj
{
public:
    struct EventEntry
    {
        std::wstring name;
        unsigned int secondsToNextStart; // at the moment the list was received
        bool active;
    };

    CNewUIEventWindow();
    virtual ~CNewUIEventWindow();

    bool Create(CNewUIManager* pNewUIMng, int x, int y);
    void Release();

    // Called by the network layer for each EventListEntry the server pushes. index/count
    // delimit one list: index 0 starts a fresh list, the entry at count-1 commits it.
    void ReceiveEntry(int index, int count, const wchar_t* name, unsigned int secondsToNextStart, bool active,
                      unsigned int serverSecondsOfDay);

    void OpenningProcess();
    void ClosingProcess();

    bool UpdateMouseEvent() override;
    bool UpdateKeyEvent() override;
    bool Update() override;
    bool Render() override;
    float GetLayerDepth() override;

private:
    void RenderFrame();
    void RenderList(unsigned int elapsedSeconds);
    int PageCount() const;

    CNewUIManager* m_pNewUIMng;
    POINT m_Pos;
    int m_page;
    unsigned int m_serverSecondsOfDay; // server clock at the moment the list was received
    std::vector<EventEntry> m_events;  // the committed list which is shown
    std::vector<EventEntry> m_pending; // filled while a push is being received
    DWORD m_receiveTick;               // GetTickCount() when the shown list was committed
};
} // namespace SEASON3B
