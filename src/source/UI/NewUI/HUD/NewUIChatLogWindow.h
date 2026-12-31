#ifndef _NEWCHATLONGWINDOW_H_
#define _NEWCHATLONGWINDOW_H_

#pragma once

#include "UI/NewUI/NewUIBase.h"
#include "Render/Textures/ZzzTexture.h"
#include "UI/NewUI/Widgets/NewUIChatInputBox.h"

#pragma warning(disable : 4786)
#include <string>
#include <vector>
#include <chrono>

namespace SEASON3B
{
    class CNewUIManager;

    enum MESSAGE_TYPE
    {
        TYPE_ALL_MESSAGE = 0,
        TYPE_CHAT_MESSAGE,
        TYPE_WHISPER_MESSAGE,
        TYPE_SYSTEM_MESSAGE,
        TYPE_ERROR_MESSAGE,
        TYPE_PARTY_MESSAGE,
        TYPE_GUILD_MESSAGE,
        TYPE_UNION_MESSAGE,
        TYPE_GENS_MESSAGE,
        TYPE_GM_MESSAGE,

        NUMBER_OF_TYPES,
        TYPE_UNKNOWN = 0xFFFFFFFF
    };

    template <class T>
    class TMessageText
    {
    public:
        // How long a message stays fully visible before it fades (see CNewUIChatLogWindow).
        static constexpr float DEFAULT_VISIBLE_SECONDS = 60.0f;

    private:
        typedef std::wstring type_string;

        type_string	m_strID, m_strText;
        MESSAGE_TYPE m_MsgType;
        DWORD m_dwIndentSize;
        std::chrono::steady_clock::time_point m_createdAt;
        float m_visibleSeconds = DEFAULT_VISIBLE_SECONDS;
        bool m_isPostContinuation = false;
        // Set by ScopedMessageLifetime for the messages created while it lives.
        static inline float ms_nextVisibleSeconds = DEFAULT_VISIBLE_SECONDS;

    public:
        TMessageText() : m_MsgType(TYPE_UNKNOWN), m_dwIndentSize(0) {}
        static void SetNextVisibleSeconds(float seconds) { ms_nextVisibleSeconds = seconds; }
        ~TMessageText() { Release(); }

        bool Create(const type_string& strID, const type_string& strText, MESSAGE_TYPE MsgType)
        {
            if (MsgType >= NUMBER_OF_TYPES)
                return false;

            m_strID = strID;
            m_strText = strText;
            m_MsgType = MsgType;
            m_createdAt = std::chrono::steady_clock::now();
            m_visibleSeconds = ms_nextVisibleSeconds;

            return true;
        }
        void Release()
        {
            m_strID.resize(0);
            m_strText.resize(0);
            m_MsgType = TYPE_UNKNOWN;
        }

        // The second line of a long /post message carries no sender, but is drawn like its first line.
        void SetPostContinuation(bool isPostContinuation)
        {
            m_isPostContinuation = isPostContinuation;
        }
        bool IsPostContinuation() const
        {
            return m_isPostContinuation;
        }
        const type_string& GetID() const { return m_strID; }
        const type_string& GetText() const { return m_strText; }
        MESSAGE_TYPE GetType() const { return m_MsgType; }
        float GetVisibleSeconds() const { return m_visibleSeconds; }
        float GetAgeSeconds() const
        {
            return std::chrono::duration<float>(std::chrono::steady_clock::now() - m_createdAt).count();
        }
    };

    typedef TMessageText<wchar_t> CMessageText;

    // Messages added while this object lives stay fully visible for a shorter or longer time than the default.
    class ScopedMessageLifetime
    {
    public:
        explicit ScopedMessageLifetime(float visibleSeconds) { CMessageText::SetNextVisibleSeconds(visibleSeconds); }
        ~ScopedMessageLifetime() { CMessageText::SetNextVisibleSeconds(CMessageText::DEFAULT_VISIBLE_SECONDS); }
        ScopedMessageLifetime(const ScopedMessageLifetime&) = delete;
        ScopedMessageLifetime& operator=(const ScopedMessageLifetime&) = delete;
    };

    class CNewUIChatLogWindow : public CNewUIObj
    {
    public:
        enum IMAGE_LIST
        {
            IMAGE_SCROLL_TOP = BITMAP_INTERFACE_NEW_CHATLOGWND_BEGIN,	//. newui_scrollbar_up.tga
            IMAGE_SCROLL_MIDDLE,	//. newui_scrollbar_m.tga
            IMAGE_SCROLL_BOTTOM,	//. newui_scrollbar_down.tga
            IMAGE_SCROLLBAR_ON,		//. newui_scroll_on.tga
            IMAGE_SCROLLBAR_OFF,	//. newui_scroll_off.tga
            IMAGE_DRAG_BTN,			//. newui_scrollbar_stretch.tga
        };

    private:
        static constexpr int MAX_CHAT_BUFFER_SIZE = 60;
        static constexpr int MAX_NUMBER_OF_LINES = 200;
        static constexpr float WND_WIDTH = CNewUIChatInputBox::CHATBOX_WIDTH;
        static constexpr float FONT_LEADING = 4.0f;
        static constexpr float WND_TOP_BOTTOM_EDGE = 2.0f;
        static constexpr float WND_LEFT_RIGHT_EDGE = 4.0f;
        static constexpr float RESIZING_BTN_WIDTH = WND_WIDTH;
        static constexpr float RESIZING_BTN_HEIGHT = 10.0f;
        static constexpr float SCROLL_BAR_WIDTH = 7.0f;
        static constexpr float SCROLL_TOP_BOTTOM_PART_HEIGHT = 3.0f;
        static constexpr float SCROLL_MIDDLE_PART_HEIGHT = 13.0f;
        static constexpr float SCROLL_BTN_WIDTH = 15.0f;
        static constexpr float SCROLL_BTN_HEIGHT = 30.0f;
        static constexpr float CLIENT_WIDTH = WND_WIDTH - SCROLL_BAR_WIDTH * 2.0f - (WND_LEFT_RIGHT_EDGE * 2.0f);
        enum EVENT_STATE
        {
            EVENT_NONE = 0,
            EVENT_CLIENT_WND_HOVER,
            EVENT_SCROLL_BTN_DOWN,
            EVENT_RESIZING_BTN_HOVER,
            EVENT_RESIZING_BTN_DOWN,
            EVENT_RESIZING_BTN_UP,
        };

        typedef std::wstring type_string;
        typedef std::vector<CMessageText*>	type_vector_msgs;
        typedef std::vector<type_string>	type_vector_filters;

        CNewUIManager* m_pNewUIMng;

        type_vector_msgs	m_vecAllMsgs;
        type_vector_msgs	m_VecChatMsgs;
        type_vector_msgs	m_vecWhisperMsgs;
        type_vector_msgs	m_vecPartyMsgs;
        type_vector_msgs	m_vecGuildMsgs;
        type_vector_msgs	m_vecUnionMsgs;
        type_vector_msgs	m_vecGensMsgs;
        type_vector_msgs	m_VecSystemMsgs;
        type_vector_msgs	m_vecErrorMsgs;
        type_vector_msgs	m_vecGMMsgs;
        type_vector_filters	m_vecFilters;

        POINT	m_WndPos, m_ScrollBtnPos;
        SIZE	m_WndSize;
        int		m_nShowingLines;

        MESSAGE_TYPE		m_CurrentRenderMsgType;
        bool				m_bShowChatLog;
        int		m_iCurrentRenderEndLine;
        int		m_iGrapRelativePosY;
        float	m_fBackAlpha;

        EVENT_STATE			m_EventState;

        bool m_bShowFrame;
        bool m_bPointedMessage;
        int m_iPointedMessageIndex;

        void Init();
        void LoadImages();
        void UnloadImages();

        bool RenderBackground();
        bool RenderMessages();
        bool RenderFrame();

    public:
        CNewUIChatLogWindow();
        ~CNewUIChatLogWindow() override;

        bool Create(CNewUIManager* pNewUIMng, int x, int y, int nShowingLines = 6);
        void Release();

        void SetPosition(int x, int y);
        void AddText(const type_string& strID, const type_string& strText, MESSAGE_TYPE MsgType, MESSAGE_TYPE ErrMsgType = TYPE_ALL_MESSAGE);
        void RemoveFrontLine(MESSAGE_TYPE MsgType);
        void Clear(MESSAGE_TYPE MsgType);
        void ClearAll();

        size_t GetNumberOfLines(MESSAGE_TYPE MsgType);
        MESSAGE_TYPE GetCurrentMsgType() const;

        void ChangeMessage(MESSAGE_TYPE MsgType);

        void ShowChatLog();
        void HideChatLog();

        int GetCurrentRenderEndLine() const;
        void Scrolling(int nRenderEndLine);

        void SetFilterText(const type_string& strFilterText);
        void ResetFilter();

        void SetSizeAuto();
        void SetNumberOfShowingLines(int nShowingLines, OUT LPSIZE lpBoxSize = NULL);
        size_t GetNumberOfShowingLines() const;
        void SetBackAlphaAuto();
        void SetBackAlpha(float fAlpha);
        float GetBackAlpha() const;

        void ShowFrame();
        void HideFrame();
        bool IsShowFrame();

        bool UpdateMouseEvent() override;
        bool UpdateKeyEvent() override;
        bool Update() override;
        bool Render() override;

        float GetLayerDepth() override;	//. 6.1f
        float GetKeyEventOrder() override;	//. 8.0f

        void UpdateWndSize();
        void UpdateScrollPos();

    protected:
        type_vector_msgs* GetMsgs(MESSAGE_TYPE MsgType);
        void ProcessAddText(const type_string& strID, const type_string& strText, MESSAGE_TYPE MsgType, MESSAGE_TYPE ErrMsgType);

        void SeparateText(IN const type_string& strID, IN const type_string& strText, MESSAGE_TYPE MsgType,
                          OUT type_string& strText1, OUT type_string& strText2);

        bool CheckFilterText(const type_string& strTestText);
        void AddFilterWord(const type_string& strWord);
    };

    class CNewUISystemLogWindow : public CNewUIObj
    {
    private:
        enum
        {
            MAX_MSG_BUFFER_SIZE = 6,
            MAX_NUMBER_OF_LINES = 6,
            WND_WIDTH = CNewUIChatInputBox::CHATBOX_WIDTH,
            FONT_LEADING = 4,
            WND_TOP_BOTTOM_EDGE = 2,
            WND_LEFT_RIGHT_EDGE = 4,
            CLIENT_WIDTH = WND_WIDTH - (WND_LEFT_RIGHT_EDGE * 2),
        };


        typedef std::wstring type_string;
        typedef std::vector<CMessageText*>	type_vector_msgs;

        CNewUIManager* m_pNewUIMng;

        type_vector_msgs	m_vecAllMsgs;

        POINT	m_WndPos;
        SIZE	m_WndSize;
        int		m_nShowingLines;

        int		m_iCurrentRenderEndLine;
        float	m_fBackAlpha;
        bool    m_bShowMessages;

        void Init();

        bool RenderMessages();

        void RemoveFrontLine();
        int GetCurrentRenderEndLine() const;

    public:
        CNewUISystemLogWindow();
        ~CNewUISystemLogWindow() override;

        bool Create(CNewUIManager* pNewUIMng, int x, int y);
        void Release();

        void SetPosition(int x, int y);
        void AddText(const type_string& strText, MESSAGE_TYPE MsgType);

        void ClearAll();
        void ShowMessages() { m_bShowMessages = true; }
        void HideMessages() { m_bShowMessages = false; }

        bool UpdateMouseEvent() override;
        bool UpdateKeyEvent() override;
        bool Update() override;
        bool Render() override;

        float GetLayerDepth() override;
        float GetKeyEventOrder() override;

        bool CheckChatRedundancy(const type_string& strText, int iSearchLine = 1);
    };
}

#endif // _NEWCHATLONGWINDOW_H_
