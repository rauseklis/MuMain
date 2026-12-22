#pragma once

#include <functional>
#include <array>
#include <set>
#include <string>
#include <thread>
#include <atomic>
#include <cstdint>

#include "AttackFollowUp.h"
#include "HelperClock.h"
#include "MuHelperData.h"
#include "ObtainReason.h"

namespace MUHelper
{
class CMuHelper
{
public:
    CMuHelper() = default;
    ~CMuHelper() = default;

public:
    static void CALLBACK TimerProc(HWND hwnd, UINT uMsg, UINT_PTR idEvent, DWORD dwTime);

    ConfigData GetConfig() const;
    void Save(const ConfigData& config);
    void Load(const ConfigData& config);
    void Start();
    void Stop();
    void Toggle();
    void TriggerStart();
    void TriggerStop();
    void HandleCancelInput(bool cancelPressed);
    bool IsActive()
    {
        return m_bActive;
    }
    void AddCost(int iCost)
    {
        m_iTotalCost += iCost;
    }
    int GetTotalCost()
    {
        return m_iTotalCost;
    }

    void AddTarget(int iTargetId, bool bIsAttacking);
    void DeleteTarget(int iTargetId);
    void DeleteAllTargets();

    // Self-defense: a player just attacked the hero. While UseSelfDefense is on, the helper
    // strikes that player back until the aggression stops (see GetSelfDefenseTarget).
    void OnAttackedByPlayer(int iAttackerId);

    void AddItem(int iItemId, POINT posDropped);
    void DeleteItem(int iItemId);

private:
    void WorkLoop(HWND hWnd, UINT uMsg, UINT_PTR idEvent, DWORD dwTime);
    void Work();
    void FollowUpAttack();
    void UpdateSecondsCounters(int iSecondsElapsed);
    void ResetRunState();
    void CancelActions();
    int ActivatePet();
    int Buff();
    int BuffTarget(CHARACTER* pTargetChar, ActionSkillType iBuffSkill);
    int RecoverHealth();
    int Heal();
    int HealSelf(ActionSkillType iHealingSkill);
    int DrainLife();
    int ConsumePotion();
    int Attack();
    int RepairEquipments();
    int Regroup();
    ActionSkillType SelectAttackSkill();
    int SimulateAttack(ActionSkillType iSkill);
    void RecordAttack(bool bWasSwinging, bool bLanded);
    int SimulateSkill(ActionSkillType iSkill, bool bTargetRequired, int iTarget);
    int SimulateBasicAttack(int iTarget, bool bAllowPlayers = false);
    int GetSelfDefenseTarget();
    int SimulateComboAttack();
    int GetNearestTarget();
    int GetFarthestAttackingTarget();
    void CleanupTargets();
    int ComputeDistanceByRange(int iRange);
    int ComputeDistanceFromTarget(CHARACTER* pTarget);
    bool IsInHuntingArea(CHARACTER* pTarget);
    bool IsWantedTarget(int iTargetId);
    int ComputeDistanceBetween(POINT posA, POINT posB);
    int SimulateMove(POINT posMove);
    int ObtainItem();
    int SelectItemToObtain();
    ObtainReason GetObtainReason(int iItemId);
    void LogPickupConfig();
    void LogObtainedItem(int iItemId);
    ActionSkillType GetHealingSkill();
    ActionSkillType GetDrainLifeSkill();
    bool HasAssignedBuffSkill();
    bool IsSelfPositionSkill(ActionSkillType iSkill);

private:
    ConfigData m_config;
    POINT m_posOriginal;
    std::thread m_timerThread;
    std::atomic<bool> m_bActive{false};
    bool m_bStartPending = false;
    bool m_bStopRequested = false;
    std::set<int> m_setTargets;
    std::set<int> m_setTargetsAttacking;
    std::set<int> m_setItems;
    // Self-defense target: the key of a player who recently attacked the hero, and the time (ms)
    // the counter-attack stays active. Written from the packet thread, read from the work thread.
    std::atomic<int> m_iSelfDefensePlayer{-1};
    std::atomic<std::uint64_t> m_uSelfDefenseUntilMs{0};
    int m_iCurrentItem;
    int m_iCurrentTarget;
    int m_iCurrentBuffIndex;
    int m_iCurrentBuffPartyIndex;
    int m_iCurrentHealPartyIndex;
    int m_iComboState;
    ActionSkillType m_iCurrentSkill;
    int m_iHuntingDistance;
    int m_iObtainingDistance;
    HelperClock m_clock;
    AttackFollowUp m_attackFollowUp;
    int m_iSecondsElapsed;
    int m_iSecondsAway;
    bool m_bTimerActivatedBuffOngoing;
    bool m_bPetActivated;
    int m_iTotalCost;
};

extern CMuHelper g_MuHelper;
} // namespace MUHelper
