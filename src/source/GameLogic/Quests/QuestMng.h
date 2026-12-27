//*****************************************************************************
// File: QuestMng.h
//*****************************************************************************
#pragma once

#include "GameLogic/Quests/QuestItems.h"
#include "Network/Server/WSclient.h"

#define QM_MAX_ND_ANSWER 10
#define QM_MAX_ANSWER 5
#define QM_MAX_REQUEST_REWARD_TEXT_LEN 64

struct SNPCDialogue
{
    int m_nNPCWords;
    int m_anAnswer[QM_MAX_ND_ANSWER * 2];
};

#pragma pack(push, 1)
struct SQuestProgress
{
    BYTE m_byUIType;
    int m_nNPCWords;
    int m_nPlayerWords;
    int m_anAnswer[QM_MAX_ANSWER];
    int m_nSubject;
    int m_nSummary;
};
#pragma pack(pop)

struct SQuestRequest
{
    DWORD m_dwType;
    WORD m_wIndex;
    DWORD m_dwValue;
#ifdef ASG_ADD_TIME_LIMIT_QUEST
    DWORD m_dwCurValue;
#else  // ASG_ADD_TIME_LIMIT_QUEST
    WORD m_wCurValue;
#endif // ASG_ADD_TIME_LIMIT_QUEST
    ITEM* m_pItem;
};

struct SQuestReward
{
    DWORD m_dwType;
    WORD m_wIndex;
    DWORD m_dwValue;
    ITEM* m_pItem;
};

struct SQuestRequestReward
{
    BYTE m_byRequestCount;
    BYTE m_byGeneralRewardCount;
    BYTE m_byRandRewardCount;
    BYTE m_byRandGiveCount;
    SQuestRequest m_aRequest[5];
    SQuestReward m_aReward[5];
};

enum REQUEST_REWARD_CLASSIFY
{
    RRC_NONE = 0,
    RRC_REQUEST = 1,
    RRC_REWARD = 2
};

struct SRequestRewardText
{
    HFONT m_hFont;
    DWORD m_dwColor;
    wchar_t m_szText[QM_MAX_REQUEST_REWARD_TEXT_LEN];
    REQUEST_REWARD_CLASSIFY m_eRequestReward; //
    DWORD m_dwType;
    WORD m_wIndex;
    ITEM* m_pItem;
};

typedef std::map<DWORD, SNPCDialogue> NPCDialogueMap;
typedef std::map<DWORD, SQuestProgress> QuestProgressMap;
typedef std::map<int, std::wstring> QuestWordsMap;
typedef std::map<DWORD, SQuestRequestReward> QuestRequestRewardMap;
typedef std::list<DWORD> DWordList;

class CQuestMng
{
protected:
    NPCDialogueMap m_mapNPCDialogue;
    QuestProgressMap m_mapQuestProgress;
    QuestWordsMap m_mapQuestWords;
    QuestRequestRewardMap m_mapQuestRequestReward;

    std::map<WORD, bool> m_mapEPRequestRewardState;

    int m_nNPCIndex;
    const wchar_t* m_szNPCName; // [MAX_MONSTER_NAME] ;

    DWordList m_listQuestIndexByEtc;
    DWordList m_listCurQuestIndex;

public:
    CQuestMng();
    virtual ~CQuestMng();

    void LoadQuestScript();
    void SetQuestRequestReward(const BYTE* pbyRequestRewardPacket);
    const SQuestRequestReward* GetRequestReward(DWORD dwQuestIndex);

    void SetNPC(int nNPCIndex);
    int GetNPCIndex();
    const wchar_t* GetNPCName();

    void SetCurQuestProgress(DWORD dwQuestIndex);

    const wchar_t* GetWords(int nWordsIndex);
    const wchar_t* GetNPCDlgNPCWords(DWORD dwDlgState);
    const wchar_t* GetNPCDlgAnswer(DWORD dwDlgState, int nAnswer);
    int GetNPCDlgAnswerResult(DWORD dwDlgState, int nAnswer);
    const wchar_t* GetNPCWords(DWORD dwQuestIndex);
    const wchar_t* GetPlayerWords(DWORD dwQuestIndex);
    const wchar_t* GetAnswer(DWORD dwQuestIndex, int nAnswer);
    const wchar_t* GetSubject(DWORD dwQuestIndex);
    const wchar_t* GetSummary(DWORD dwQuestIndex);
    bool IsRequestRewardQS(DWORD dwQuestIndex);
    bool GetRequestRewardText(SRequestRewardText* aDest, int nDestCount, DWORD dwQuestIndex);
    void SetEPRequestRewardState(DWORD dwQuestIndex, bool ProgressState);
    bool IsEPRequestRewardState(DWORD dwQuestIndex);
    bool IsQuestByEtc(DWORD dwQuestIndex);

    void SetQuestIndexByEtcList(DWORD* adwSrcQuestIndex, int nIndexCount);
    bool IsQuestIndexByEtcListEmpty();
    void SendQuestIndexByEtcSelection();
    void DelQuestIndexByEtcList(DWORD dwQuestIndex);

    void SetCurQuestIndexList(DWORD* adwCurQuestIndex, int nIndexCount);
    void AddCurQuestIndexList(DWORD dwQuestIndex);
    void RemoveCurQuestIndexList(DWORD dwQuestIndex);
    bool IsIndexInCurQuestIndexList(DWORD dwQuestIndex);

    // Quest markers above npcs: 1 = a quest is available (yellow ?), 2 = a quest can be handed in (green !).
    void SetNpcMarkers(const std::map<WORD, BYTE>& markers);

    void SetHonorPoints(std::uint32_t points)
    {
        m_honorPoints = points;
    }
    std::uint32_t GetHonorPoints() const
    {
        return m_honorPoints;
    }
    void SetItemGoals(const std::map<int, int>& goals)
    {
        m_itemGoals = goals;
    }
    int GetItemGoal(int itemType) const
    {
        const auto goal = m_itemGoals.find(itemType);
        return goal != m_itemGoals.end() ? goal->second : 0;
    }
    BYTE GetNpcMarker(WORD npcNumber) const;

protected:
    std::map<WORD, BYTE> m_mapNpcMarker;
    std::uint32_t m_honorPoints = 0;
    std::map<int, int> m_itemGoals;

    void LoadNPCDialogueScript();
    void LoadQuestProgressScript();
    void LoadQuestWordsScript();
};

// The name of the event of an event request, e.g. "Blood Castle".
const wchar_t* GetQuestEventName(DWORD type);

extern CQuestMng g_QuestMng;
