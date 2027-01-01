#include "stdafx.h"
#include "GameLogic/Automation/Attack.h"
#include "GameLogic/Automation/Movement.h"
#include "GameLogic/Automation/Pickup.h"
#include "GameLogic/Automation/Skill.h"
#include "GameLogic/Combat/SkillExecution.h"

#include <thread>
#include <atomic>
#include <chrono>
#include <cmath>
#include <limits>
#include <mutex>

#include "Engine/AI/ZzzAI.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInterface.h"
#include "Engine/Object/PlayerActionState.h"
#include "UI/NewUI/NewUISystem.h"
#include "Core/Utilities/Log/muConsoleDebug.h"
#include "Character/CharacterManager.h"
#include "GameLogic/Skills/SkillManager.h"
#include "GameLogic/Social/PartyManager.h"
#include "World/MapInfra/MapManager.h"
#include "Network/Server/WSclient.h"
#include "GameLogic/Items/ItemCategories.h"
#include "Core/Text/Utf8.h"
#include "Core/Utilities/Log/MuLogger.h"

#include "MuHelper.h"
#include "ExtraItemFilter.h"
#include "HuntingArea.h"
#include "PickupFollowUp.h"
#include "Scenes/SceneCore.h"

constexpr int MAX_ACTIONABLE_DISTANCE = 10;
constexpr int DEFAULT_DURABILITY_THRESHOLD = 50;

// How long the helper keeps striking a player back after their last hit on the hero.
// Each incoming hit renews it, so the counter-attack lasts exactly as long as the aggression.
constexpr std::uint64_t SELF_DEFENSE_WINDOW_MS = 4000;

namespace
{
std::uint64_t NowMs()
{
    using namespace std::chrono;
    return static_cast<std::uint64_t>(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
}
} // namespace

SpinLock _targetsLock;
SpinLock _itemsLock;

// Movement/target globals are defined in ZzzInterface.cpp.
extern MovementSkill g_MovementSkill;
extern int SelectedCharacter;
extern int TargetX;
extern int TargetY;

namespace MUHelper
{
	MovementSkill& g_MovementSkill = ::g_MovementSkill;
	int& SelectedCharacter = ::SelectedCharacter;
	int& TargetX = ::TargetX;
	int& TargetY = ::TargetY;

    CMuHelper g_MuHelper;

    void CALLBACK CMuHelper::TimerProc(HWND hwnd, UINT uMsg, UINT_PTR idEvent, DWORD dwTime)
    {
        g_MuHelper.WorkLoop(hwnd, uMsg, idEvent, dwTime);
    }

    void CMuHelper::Save(const ConfigData& config)
    {
        m_config = config;

        PRECEIVE_MUHELPER_DATA netData;
        ConfigDataSerDe::Serialize(m_config, netData);

        SocketClient->ToGameServer()->SendMuHelperSaveDataRequest(reinterpret_cast<BYTE*>(&netData), sizeof(netData));
    }

    void CMuHelper::Load(const ConfigData& config)
    {
        m_config = config;
    }

    ConfigData CMuHelper::GetConfig() const {
        return m_config;
    }

    void CMuHelper::Toggle()
    {
        if (m_bActive || m_bStartPending)
        {
            TriggerStop();
            return;
        }

        TriggerStart();
    }

    void CMuHelper::TriggerStart()
    {
        if (Hero == nullptr || Hero->Dead > 0 || Hero->SafeZone || SocketClient == nullptr ||
            SocketClient->ToGameServer() == nullptr)
        {
            return;
        }

        m_bStopRequested = false;
        m_bStartPending = true;
        SocketClient->ToGameServer()->SendMuHelperStatusChangeRequest(0);
    }

    void CMuHelper::TriggerStop()
    {
        // Death, Escape, teleport and logout must cancel locally even when the
        // server has no active helper session or the connection has already died.
        m_bStopRequested = true;
        Stop();
        if (SocketClient != nullptr && SocketClient->ToGameServer() != nullptr)
        {
            SocketClient->ToGameServer()->SendMuHelperStatusChangeRequest(1);
        }
    }

    void CMuHelper::HandleCancelInput(bool cancelPressed)
    {
        if (cancelPressed && (m_bActive || m_bStartPending))
        {
            TriggerStop();
        }
    }

    void CMuHelper::Start()
    {
        m_bStartPending = false;
        if (m_bActive || m_bStopRequested || Hero == nullptr || Hero->Dead > 0 || Hero->SafeZone)
        {
            return;
        }

        ResetRunState();
        m_bActive = true;
        g_ConsoleDebug->Write(MCD_NORMAL, L"[MU Helper] Started");
    }

    void CMuHelper::ResetRunState()
    {
        m_iTotalCost = 0;
        m_iComboState = 0;
        m_iCurrentBuffIndex = 0;
        m_iCurrentBuffPartyIndex = 0;
        m_iCurrentHealPartyIndex = 0;
        m_iCurrentTarget = -1;
        m_iSelfDefensePlayer.store(-1, std::memory_order_relaxed);
        m_uSelfDefenseUntilMs.store(0, std::memory_order_relaxed);
        m_iCurrentSkill = (ActionSkillType)m_config.aiSkill[0];
        m_iCurrentItem = MAX_ITEMS;
        m_posOriginal = {Hero->PositionX, Hero->PositionY};
        ClearTargets();

        m_iHuntingDistance = ComputeDistanceByRange(m_config.iHuntingRange);
        m_iObtainingDistance = ComputeDistanceByRange(m_config.iObtainingRange);

        m_iSecondsElapsed = 0;
        m_iSecondsAway = 0;

        m_bTimerActivatedBuffOngoing = false;
        m_bPetActivated = false;

        m_clock.Start(NowMs());
        m_aSkillUsedMs.fill(NowMs());
        m_attackFollowUp.Clear();
        _itemsLock.lock();
        m_pickupRetries.Clear();
        _itemsLock.unlock();
        LogPickupConfig();
    }

    void CMuHelper::Stop()
    {
        m_bStartPending = false;
        if (!m_bActive.exchange(false))
        {
            return;
        }

        CancelActions();
        g_ConsoleDebug->Write(MCD_NORMAL, L"[MU Helper] Stopped");
    }

    void CMuHelper::CancelActions()
    {
        Attacking = -1;
        ActionTarget = -1;
        g_MovementSkill.m_bMagic = false;
        g_MovementSkill.m_iTarget = -1;
        m_iCurrentTarget = -1;
        m_iCurrentItem = MAX_ITEMS;
        ClearTargets();

        if (Hero != nullptr && SceneFlag == MAIN_SCENE)
        {
            const bool wasMoving = Hero->Movement;
            Hero->Movement = false;
            {
                std::lock_guard<SpinLock> lock(Hero->Path.Lock);
                Hero->Path.PathNum = 0;
                Hero->Path.CurrentPath = 0;
                Hero->Path.CurrentPathFloat = 0;
                Hero->Path.VisualCatchupActive = false;
            }

            // A cleared path no longer reaches MovePath's normal arrival,
            // which would otherwise end the walk/run/flying animation.
            if (wasMoving && Hero->Dead == 0)
            {
                SetPlayerStop(Hero);
            }
        }
    }

    void CMuHelper::WorkLoop(HWND hWnd, UINT uMsg, UINT_PTR idEvent, DWORD dwTime)
    {
        if (!m_bActive)
        {
            return;
        }

        if (SceneFlag != MAIN_SCENE || Hero == nullptr)
        {
            Stop();
            return;
        }

        if (Hero->Dead > 0)
        {
            TriggerStop();
            return;
        }

        if (Hero->SafeZone)
        {
            g_ConsoleDebug->Write(MCD_NORMAL, L"[MU Helper] Entered safezone. Stopping.");
            TriggerStop();
            return;
        }

        const std::uint64_t nowMs = NowMs();
        if (!m_clock.TakeFullWorkDue(nowMs))
        {
            FollowUpAttack();
            return;
        }

        Work();
        UpdateSecondsCounters(m_clock.SecondsElapsed(nowMs));
    }

    void CMuHelper::FollowUpAttack()
    {
        if (!m_attackFollowUp.IsDue(GameLogic::Automation::IsSwingInProgress()))
        {
            return;
        }

        try
        {
            Attack();
        }
        catch (...)
        {
            g_ConsoleDebug->Write(MCD_NORMAL, L"[MU Helper] Exception occurred. Ignoring...");
        }
    }

    void CMuHelper::UpdateSecondsCounters(int iSecondsElapsed)
    {
        const int iNewSeconds = iSecondsElapsed - m_iSecondsElapsed;
        if (iNewSeconds <= 0)
        {
            return;
        }

        m_iSecondsElapsed = iSecondsElapsed;

        if (!HuntingArea::Contains({m_posOriginal.x, m_posOriginal.y}, 1, {Hero->PositionX, Hero->PositionY}))
        {
            m_iSecondsAway += iNewSeconds;
        }
        else
        {
            m_iSecondsAway = 0;
        }
    }

    void CMuHelper::Work()
    {
        try
        {
            // A pet command, buff, heal, pickup or walk back comes first: no follow-up attack until it is done.
            if (!RecoverHealth() || !ActivatePet() || !Buff() || !ObtainItem() || !Regroup())
            {
                m_attackFollowUp.Clear();
                return;
            }

            Attack();

            RepairEquipments();
        }
        catch (...)
        {
            g_ConsoleDebug->Write(MCD_NORMAL, L"[MU Helper] Exception occurred. Ignoring...");
        }
    }

    void CMuHelper::OnAttackedByMonster(int iMonsterId)
    {
        if (!m_bActive)
        {
            return;
        }

        std::lock_guard<SpinLock> lock(_targetsLock);
        m_attackers.Add(iMonsterId, NowMs() + AttackerMemoryMs);
    }

    void CMuHelper::OnAttackedByPlayer(int iAttackerId)
    {
        // Only when the helper is running and self-defense is enabled. A player who hits the hero
        // becomes the counter-attack target; every further hit renews the window.
        if (!m_bActive || !m_config.bUseSelfDefense)
        {
            return;
        }

        m_iSelfDefensePlayer.store(iAttackerId, std::memory_order_relaxed);
        m_uSelfDefenseUntilMs.store(NowMs() + SELF_DEFENSE_WINDOW_MS, std::memory_order_relaxed);
    }

    int CMuHelper::GetSelfDefenseTarget()
    {
        if (!m_config.bUseSelfDefense)
        {
            return -1;
        }

        const int iAttacker = m_iSelfDefensePlayer.load(std::memory_order_relaxed);
        if (iAttacker == -1)
        {
            return -1;
        }

        // Window lapsed: the aggressor stopped hitting, so drop the grudge and return to hunting.
        if (NowMs() >= m_uSelfDefenseUntilMs.load(std::memory_order_relaxed))
        {
            m_iSelfDefensePlayer.store(-1, std::memory_order_relaxed);
            return -1;
        }

        const int iIndex = FindCharacterIndex(iAttacker);
        if (iIndex == MAX_CHARACTERS_CLIENT)
        {
            // Out of view for the moment; keep the memory - they may step back in within the window.
            return -1;
        }

        CHARACTER* pTarget = &CharactersClient[iIndex];
        if (pTarget == Hero || pTarget->Dead > 0 || !pTarget->Object.Live)
        {
            m_iSelfDefensePlayer.store(-1, std::memory_order_relaxed);
            return -1;
        }

        return iAttacker;
    }

    bool CMuHelper::IsInHuntingArea(CHARACTER* pTarget)
    {
        return HuntingArea::Contains({m_posOriginal.x, m_posOriginal.y}, m_config.iHuntingRange,
                                     {pTarget->PositionX, pTarget->PositionY});
    }

    std::vector<TargetCandidate> CMuHelper::CollectTargets(float fReach, std::uint64_t nowMs)
    {
        std::vector<TargetCandidate> candidates;
        std::lock_guard<SpinLock> lock(_targetsLock);

        for (int i = 0; i < MAX_CHARACTERS_CLIENT; ++i)
        {
            CHARACTER* pTarget = &CharactersClient[i];
            if (!pTarget->Object.Live || !IsMonster(pTarget) || pTarget->Dead > 0 ||
                m_unreachable.Contains(pTarget->Key, nowMs))
            {
                continue;
            }

            const int iDistance = ComputeDistanceFromTarget(pTarget);
            candidates.push_back({pTarget->Key, iDistance, IsInHuntingArea(pTarget),
                                  m_attackers.Contains(pTarget->Key, nowMs),
                                  iDistance <= static_cast<int>(std::ceil(fReach))});
        }

        return candidates;
    }

    float CMuHelper::AttackReach()
    {
        const int iRightHand = CharacterMachine->Equipment[EQUIPMENT_WEAPON_RIGHT].Type;
        const bool bSpear = iRightHand >= ITEM_SPEAR && iRightHand < ITEM_SPEAR + MAX_ITEM_INDEX;
        const float fPlainReach =
            GameLogic::Automation::BasicAttackRange(bSpear, gCharacterManager.GetEquipedBowType() != BOWTYPE_NONE);

        const int iSkill = m_config.aiSkill[0];
        if (iSkill <= 0 || iSkill >= MAX_SKILLS)
        {
            return fPlainReach;
        }

        return std::max(fPlainReach, gSkillManager.GetSkillDistance(static_cast<ActionSkillType>(iSkill), Hero));
    }

    void CMuHelper::UpdateTarget()
    {
        const auto candidates = CollectTargets(AttackReach(), NowMs());
        m_iCurrentTarget =
            ChooseTarget(candidates, m_iCurrentTarget, {m_config.bUseSelfDefense, m_config.bLongRangeCounterAttack});
    }

    bool CMuHelper::HasTargetInReach()
    {
        const auto candidates = CollectTargets(AttackReach(), NowMs());
        return std::any_of(candidates.begin(), candidates.end(),
                           [](const TargetCandidate& candidate) { return candidate.inReach && candidate.insideArea; });
    }

    int CMuHelper::CountMonsters(bool bAttackingOnly)
    {
        const auto candidates = CollectTargets(AttackReach(), NowMs());
        return static_cast<int>(
            std::count_if(candidates.begin(), candidates.end(), [bAttackingOnly](const TargetCandidate& candidate)
                          { return bAttackingOnly ? candidate.attackingHero : candidate.insideArea; }));
    }

    // The monster cannot be reached or has gone: leave it alone for a while.
    void CMuHelper::ForgetTarget(int iTargetId)
    {
        {
            std::lock_guard<SpinLock> lock(_targetsLock);
            m_unreachable.Add(iTargetId, NowMs() + UnreachableMemoryMs);
        }

        if (iTargetId == m_iCurrentTarget)
        {
            m_iCurrentTarget = -1;
        }
    }

    void CMuHelper::ClearTargets()
    {
        std::lock_guard<SpinLock> lock(_targetsLock);
        m_attackers.Clear();
        m_unreachable.Clear();
    }

    int CMuHelper::ComputeDistanceByRange(int iRange)
    {
        return ComputeDistanceBetween({ 0, 0 }, { iRange, iRange });
    }

    int CMuHelper::ComputeDistanceFromTarget(CHARACTER* pTarget)
    {
        const POINT posHero = { Hero->PositionX, Hero->PositionY };

        const POINT posCurrent = { pTarget->PositionX, pTarget->PositionY };
        const POINT posNext    = { pTarget->TargetX,   pTarget->TargetY };

        return std::min(
            ComputeDistanceBetween(posHero, posCurrent),
            ComputeDistanceBetween(posHero, posNext)
        );
    }

    int CMuHelper::ComputeDistanceBetween(POINT posA, POINT posB)
    {
        return HuntingArea::Distance({posA.x, posA.y}, {posB.x, posB.y});
    }

    int CMuHelper::ActivatePet()
    {
        if (!m_config.bUseDarkRaven)
        {
            return 1;
        }

        if (m_bPetActivated)
        {
            return 1;
        }

        if (m_config.iDarkRavenMode == PET_ATTACK_CEASE)
        {
            SocketClient->ToGameServer()->SendPetCommandRequest(PetType::DarkRaven, PetCommandMode::Normal, 0xFFFF);
        }
        else if (m_config.iDarkRavenMode == PET_ATTACK_AUTO)
        {
            SocketClient->ToGameServer()->SendPetCommandRequest(PetType::DarkRaven, PetCommandMode::AttackRandom, 0xFFFF);
        }
        else if (m_config.iDarkRavenMode == PET_ATTACK_TOGETHER)
        {
            SocketClient->ToGameServer()->SendPetCommandRequest(PetType::DarkRaven, PetCommandMode::AttackWithOwner, 0xFFFF);
        }

        m_bPetActivated = true;
        return 1;
    }

    int CMuHelper::Buff()
    {
        if (!HasAssignedBuffSkill())
        {
            return 1;
        }

        if (m_config.bSupportParty && g_pPartyManager->IsPartyActive())
        {
            m_iCurrentBuffPartyIndex %= PartyNumber;

            PARTY_t* pMember = &Party[m_iCurrentBuffPartyIndex];
            CHARACTER* pChar = g_pPartyManager->GetPartyMemberChar(pMember);
            int iBuffResult = 1;

            if (pChar != NULL
                && ComputeDistanceFromTarget(pChar) <= MAX_ACTIONABLE_DISTANCE)
            {
                if (!m_config.bBuffDurationParty
                    && m_config.iBuffCastInterval != 0
                    && m_iSecondsElapsed % m_config.iBuffCastInterval == 0)
                {
                    m_bTimerActivatedBuffOngoing = true;
                }

                iBuffResult = BuffTarget(pChar, (ActionSkillType)m_config.aiBuff[m_iCurrentBuffIndex]);
            }

            m_iCurrentBuffPartyIndex = (m_iCurrentBuffPartyIndex + 1) % PartyNumber;

            if (m_iCurrentBuffPartyIndex == 0)
            {
                m_iCurrentBuffIndex = (m_iCurrentBuffIndex + 1) % m_config.aiBuff.size();

                // Reaching this branch means everyone's been buffed, 
                // so we're resetting the timer activated buff flag
                if (m_iCurrentBuffIndex == 0)
                {
                    m_bTimerActivatedBuffOngoing = false;
                }
            }

            return iBuffResult;
        }
        else
        {
            m_iCurrentBuffPartyIndex = 0;

            if (!m_config.bBuffDuration
                && m_config.iBuffCastInterval != 0
                && m_iSecondsElapsed % m_config.iBuffCastInterval == 0)
            {
                m_bTimerActivatedBuffOngoing = true;
            }

            if (!BuffTarget(Hero, (ActionSkillType)m_config.aiBuff[m_iCurrentBuffIndex]))
            {
                return 0;
            }
        }

        if (m_iCurrentBuffPartyIndex == 0)
        {
            m_iCurrentBuffIndex = (m_iCurrentBuffIndex + 1) % m_config.aiBuff.size();

            // Reaching this branch means everyone's been buffed, 
            // so we're resetting the timer activated buff flag
            if (m_iCurrentBuffIndex == 0)
            {
                m_bTimerActivatedBuffOngoing = false;
            }
        }

        return 1;
    }

    int CMuHelper::BuffTarget(CHARACTER* pTargetChar, ActionSkillType iBuffSkill)
    {
        OBJECT* obj = &pTargetChar->Object;

        auto CastIfMissing = [&](bool bBuffActive, bool bTimerRespected, bool bNeedsTarget) -> int
        {
            if (!bBuffActive || (bTimerRespected && m_bTimerActivatedBuffOngoing))
            {
                if (GameLogic::Automation::IsSwingInProgress())
                    return 0;
                // A buff which cannot be cast (no mana) is tried again later.
                SimulateSkill(iBuffSkill, bNeedsTarget, pTargetChar->Key);
                // Walking over to a party member comes first.
                if (pTargetChar != Hero && Hero->Movement)
                    return 0;
            }
            return 1;
        };

        switch (iBuffSkill)
        {
        case AT_SKILL_ATTACK:
        case AT_SKILL_ATTACK_STR:
            return CastIfMissing(g_isCharacterBuff(obj, eBuff_Attack), true, true);

        case AT_SKILL_DEFENSE:
        case AT_SKILL_DEFENSE_STR:
        case AT_SKILL_DEFENSE_MASTERY:
            return CastIfMissing(g_isCharacterBuff(obj, eBuff_Defense), true, true);

        case AT_SKILL_INFINITY_ARROW:
        case AT_SKILL_INFINITY_ARROW_STR:
            return CastIfMissing(g_isCharacterBuff(obj, eBuff_InfinityArrow), false, false);

        case AT_SKILL_SOUL_BARRIER:
        case AT_SKILL_SOUL_BARRIER_STR:
        case AT_SKILL_SOUL_BARRIER_PROFICIENCY:
            return CastIfMissing(g_isCharacterBuff(obj, eBuff_WizDefense), true, true);

        case AT_SKILL_SWELL_LIFE:
        case AT_SKILL_SWELL_LIFE_STR:
        case AT_SKILL_SWELL_LIFE_PROFICIENCY:
            if (m_iComboState == 2)
            {
                return 1;
            }
            return CastIfMissing(g_isCharacterBuff(obj, eBuff_Life), true, false);

        case AT_SKILL_EXPANSION_OF_WIZARDRY:
        case AT_SKILL_EXPANSION_OF_WIZARDRY_STR:
        case AT_SKILL_EXPANSION_OF_WIZARDRY_MASTERY:
            return CastIfMissing(g_isCharacterBuff(obj, eBuff_SwellOfMagicPower), false, false);

        case AT_SKILL_ADD_CRITICAL:
        case AT_SKILL_ADD_CRITICAL_STR1:
        case AT_SKILL_ADD_CRITICAL_STR2:
        case AT_SKILL_ADD_CRITICAL_STR3:
            return CastIfMissing(g_isCharacterBuff(obj, eBuff_AddCriticalDamage), false, false);

        case AT_SKILL_ALICE_BERSERKER:
        case AT_SKILL_ALICE_BERSERKER_STR:
            return CastIfMissing(g_isCharacterBuff(obj, eBuff_Berserker), false, false);

        case AT_SKILL_ALICE_THORNS:
            return CastIfMissing(g_isCharacterBuff(obj, eBuff_Thorns), false, false);

        // Rage Fighter party buffs — self/party AoE, no explicit target needed.
        case AT_SKILL_ATT_UP_OURFORCES:
            return CastIfMissing(g_isCharacterBuff(obj, eBuff_Att_up_Ourforces), true, false);

        case AT_SKILL_HP_UP_OURFORCES:
        case AT_SKILL_HP_UP_OURFORCES_STR:
            return CastIfMissing(g_isCharacterBuff(obj, eBuff_Hp_up_Ourforces), true, false);

        case AT_SKILL_DEF_UP_OURFORCES:
        case AT_SKILL_DEF_UP_OURFORCES_STR:
        case AT_SKILL_DEF_UP_OURFORCES_MASTERY:
            return CastIfMissing(g_isCharacterBuff(obj, eBuff_Def_up_Ourforces), true, false);

        default:
            return 1;
        }
    }


    int CMuHelper::ConsumePotion()
    {
        int64_t iLife = CharacterAttribute->Life;
        int64_t iLifeMax = CharacterAttribute->LifeMax;

        if (m_config.bUseHealPotion && iLifeMax > 0 && iLife > 0)
        {
            int64_t iRemaining = (iLife * 100 + iLifeMax - 1) / iLifeMax;
            if (iRemaining <= m_config.iPotionThreshold)
            {
                int iPotionIndex = g_pMyInventory->FindHealingItemIndex();
                if (iPotionIndex != -1)
                {
                    SendRequestUse(iPotionIndex, 0);
                }
            }
        }

        return 1;
    }

    int CMuHelper::RecoverHealth()
    {
        ConsumePotion();
        return Heal() && DrainLife();
    }

    int CMuHelper::Heal()
    {
        if (!m_config.bAutoHeal)
        {
            return 1;
        }

        auto iHealingSkill = GetHealingSkill();
        if (iHealingSkill == AT_SKILL_UNDEFINED)
        {
            return 1;
        }

        if (m_config.bAutoHealParty && g_pPartyManager->IsPartyActive())
        {
            m_iCurrentHealPartyIndex %= PartyNumber;

            PARTY_t* pMember = &Party[m_iCurrentHealPartyIndex];
            CHARACTER* pChar = g_pPartyManager->GetPartyMemberChar(pMember);
            int iHealResult = 1;

            if (pChar != NULL)
            {
                if (pChar == Hero)
                {
                    iHealResult = HealSelf(iHealingSkill);
                }
                else if (pMember->stepHP * 10 <= m_config.iHealPartyThreshold
                    && ComputeDistanceFromTarget(pChar) <= MAX_ACTIONABLE_DISTANCE)
                {
                    // Only the walk over to the member holds the hunting up.
                    SimulateSkill(iHealingSkill, true, pChar->Key);
                    iHealResult = Hero->Movement ? 0 : 1;
                }
            }

            m_iCurrentHealPartyIndex = (m_iCurrentHealPartyIndex + 1) % PartyNumber;

            return iHealResult;
        }
        else
        {
            m_iCurrentHealPartyIndex = 0;
            return HealSelf(iHealingSkill);
        }

        return 1;
    }

    int CMuHelper::HealSelf(ActionSkillType iHealingSkill)
    {
        int64_t iLife = CharacterAttribute->Life;
        int64_t iLifeMax = CharacterAttribute->LifeMax;
        int64_t iRemaining = (iLife * 100 + iLifeMax - 1) / iLifeMax;

        if (iRemaining <= m_config.iHealThreshold)
        {
            SimulateSkill(iHealingSkill, true, HeroKey);
        }

        return 1;
    }

    int CMuHelper::DrainLife()
    {
        if (!m_config.bUseDrainLife)
        {
            return 1;
        }

        auto iDrainLife = GetDrainLifeSkill();
        if (iDrainLife == AT_SKILL_UNDEFINED)
        {
            return 1;
        }

        int64_t iLife = CharacterAttribute->Life;
        int64_t iLifeMax = CharacterAttribute->LifeMax;
        int64_t iRemaining = (iLife * 100 + iLifeMax - 1) / iLifeMax;

        if (iRemaining <= m_config.iHealThreshold)
        {
            UpdateTarget();
            if (m_iCurrentTarget != -1)
            {
                SimulateSkill(iDrainLife, true, m_iCurrentTarget);
            }
        }

        return 1;
    }

    int CMuHelper::RepairEquipments()
    {
        if (m_config.bRepairItem)
        {
            for (int i = 0; i < MAX_EQUIPMENT; i++)
            {
                ITEM* pItem = &CharacterMachine->Equipment[i];
                if (!pItem || pItem->Type == -1)
                {
                    continue;
                }

                ITEM_ATTRIBUTE* pAttr = &ItemAttribute[pItem->Type];
                if (!pAttr)
                {
                    continue;
                }

                int iLevel = pItem->Level;
                int iDurability = pItem->Durability;
                int iMaxDurability = CalcMaxDurability(pItem, pAttr, iLevel);

                int64_t iHealth = (iDurability * 100 + iMaxDurability - 1) / iMaxDurability;

                if (iHealth <= DEFAULT_DURABILITY_THRESHOLD)
                {
                    int64_t iGoldCost = CalcSelfRepairCost(ItemValue(pItem, 2), iDurability, iMaxDurability, pItem->Type);
                    if (iGoldCost <= CharacterMachine->Gold)
                    {
                        SocketClient->ToGameServer()->SendRepairItemRequest(i, 1);
                    }
                }
            }
        }

        return 1;
    }

    int CMuHelper::Attack()
    {
        // Self-defense first: while a player is actively attacking the hero, strike that player
        // back instead of hunting monsters. The window is renewed on every incoming hit; when the
        // aggressor stops, GetSelfDefenseTarget lapses and the helper falls back to its monsters.
        const int iDefendAgainst = GetSelfDefenseTarget();
        const bool bSelfDefense = iDefendAgainst != -1;
        if (bSelfDefense)
        {
            m_iCurrentTarget = iDefendAgainst;
        }
        else
        {
            UpdateTarget();
            if (m_iCurrentTarget == -1)
            {
                m_iComboState = 0;
                m_attackFollowUp.Clear();
                return 0;
            }
        }

        // A combo needs all three skills; with an empty slot the helper attacks as usual.
        const bool bComboReady = m_config.bUseCombo && std::all_of(m_config.aiSkill.begin(), m_config.aiSkill.end(),
                                                                   [](uint32_t skill) { return skill != 0; });
        if (bComboReady && !bSelfDefense)
        {
            return SimulateComboAttack();
        }

        const int iSlot = SelectAttackSkill();
        m_iCurrentSkill = iSlot >= 0 ? static_cast<ActionSkillType>(m_config.aiSkill[iSlot]) : AT_SKILL_UNDEFINED;
        if (m_iCurrentSkill > AT_SKILL_UNDEFINED)
        {
            const float fSkillDistance = gSkillManager.GetSkillDistance(m_iCurrentSkill, Hero);
            if (GameLogic::Combat::CanExecuteSkill(Hero, m_iCurrentSkill, fSkillDistance))
            {
                const int iCast = SimulateAttack(m_iCurrentSkill);
                if (iCast == 1)
                {
                    m_aSkillUsedMs[iSlot] = NowMs();
                }
                return iCast;
            }
        }

        // For self-defense always allow a plain attack back, even if the fallback basic attack is off,
        // so the helper actually defends. A plain attack may hit a player (bAllowPlayers) here.
        if (m_config.bFallbackBasicAttack || bSelfDefense)
        {
            if (!Hero->Movement)
            {
                return SimulateBasicAttack(m_iCurrentTarget, bSelfDefense);
            }
        }

        // Nothing was tried: wait for the next full work.
        m_attackFollowUp.Clear();
        return 1;
    }

    int CMuHelper::SelectAttackSkill()
    {
        const std::uint64_t nowMs = NowMs();
        const size_t safeSize = std::min({m_config.aiSkill.size(), m_config.aiSkillCondition.size(), m_config.aiSkillInterval.size()});
        for (int i = 1; i < (int)safeSize; i++)
        {
            const int iSkillId = m_config.aiSkill[i];
            if (iSkillId <= 0 || iSkillId >= MAX_SKILLS)
            {
                continue;
            }

            const auto eSkill = static_cast<ActionSkillType>(iSkillId);
            if (!GameLogic::Combat::CanExecuteSkill(Hero, eSkill, gSkillManager.GetSkillDistance(eSkill, Hero)))
            {
                continue;
            }

            if ((m_config.aiSkillCondition[i] & ON_TIMER) && m_config.aiSkillInterval[i] != 0 &&
                nowMs - m_aSkillUsedMs[i] >= m_config.aiSkillInterval[i] * std::uint64_t{1000})
            {
                return i;
            }

            if (m_config.aiSkillCondition[i] & ON_CONDITION)
            {
                int iCount = 0;
                if (m_config.aiSkillCondition[i] & ON_MOBS_NEARBY)
                {
                    iCount = CountMonsters(false);
                }
                else if (m_config.aiSkillCondition[i] & ON_MOBS_ATTACKING)
                {
                    iCount = CountMonsters(true);
                }
                else
                {
                    continue;
                }

                if (((m_config.aiSkillCondition[i] & ON_MORE_THAN_TWO_MOBS)   && iCount >= 2)
                    || ((m_config.aiSkillCondition[i] & ON_MORE_THAN_THREE_MOBS) && iCount >= 3)
                    || ((m_config.aiSkillCondition[i] & ON_MORE_THAN_FOUR_MOBS)  && iCount >= 4)
                    || ((m_config.aiSkillCondition[i] & ON_MORE_THAN_FIVE_MOBS)  && iCount >= 5))
                {
                    return i;
                }
            }
        }

        return m_config.aiSkill[0] > 0 ? 0 : -1;
    }

    int CMuHelper::SimulateComboAttack()
    {
        for (int i = 0; i < m_config.aiSkill.size(); i++)
        {
            if (m_config.aiSkill[i] == 0)
            {
                m_attackFollowUp.Clear();
                return 0;
            }
        }

        if (SimulateAttack((ActionSkillType)m_config.aiSkill[m_iComboState]))
        {
            m_iComboState = (m_iComboState + 1) % 3;
        }

        return 1;
    }

    int CMuHelper::SimulateAttack(ActionSkillType iSkill)
    {
        const int iTargetIndex = FindCharacterIndex(m_iCurrentTarget);
        if (IsSelfPositionSkill(iSkill) && iTargetIndex != MAX_CHARACTERS_CLIENT)
        {
            CHARACTER* pTarget = &CharactersClient[iTargetIndex];
            const int iRadius = std::max(2, static_cast<int>(gSkillManager.GetSkillDistance(iSkill, Hero)));
            if (ComputeDistanceFromTarget(pTarget) > iRadius)
            {
                m_attackFollowUp.Clear();
                if (GameLogic::Automation::WalkTo(pTarget->PositionX, pTarget->PositionY) ==
                    GameLogic::Automation::MoveResult::NoPath)
                {
                    ForgetTarget(m_iCurrentTarget);
                }
                return 0;
            }
        }

        const bool bWasSwinging = GameLogic::Automation::IsSwingInProgress();
        const int iCast = SimulateSkill(iSkill, true, m_iCurrentTarget);
        RecordAttack(bWasSwinging, iCast == 1);
        return iCast;
    }

    void CMuHelper::RecordAttack(bool bWasSwinging, bool bLanded)
    {
        // Refused only because the previous swing still runs: the follow-up keeps waiting for that swing to end.
        if (bWasSwinging)
        {
            return;
        }

        m_attackFollowUp.OnAttack(bLanded, GameLogic::Automation::IsSwingInProgress());
    }

    int CMuHelper::SimulateSkill(ActionSkillType iSkill, bool bTargetRequired, int iTarget)
    {
        using GameLogic::Automation::SkillResult;

        // Players are allowed here, and must be: the helper casts its buffs and
        // heals on party members and on the hero itself. Only the plain attack
        // is monster-only, as it always was. A target that is not attackable is
        // still refused by the primitive when it is dead.
        const SkillResult result =
            GameLogic::Automation::CastSkill(iSkill, bTargetRequired, iTarget, true, m_iHuntingDistance);

        if (iTarget != -1 && GameLogic::Automation::ShouldForgetTarget(result))
        {
            ForgetTarget(iTarget);
        }

        return result == SkillResult::Cast ? 1 : 0;
    }

    int CMuHelper::SimulateBasicAttack(int iTarget, bool bAllowPlayers)
    {
        using GameLogic::Automation::AttackResult;

        // No target is not a failed attack: without this the helper asks the
        // automation for object -1 and then forgets a target it never had.
        if (iTarget == -1)
        {
            m_attackFollowUp.Clear();
            return 0;
        }

        const bool bWasSwinging = GameLogic::Automation::IsSwingInProgress();
        const AttackResult result = GameLogic::Automation::AttackObject(iTarget, bAllowPlayers, m_iHuntingDistance);

        if (GameLogic::Automation::ShouldForgetTarget(result))
        {
            ForgetTarget(iTarget);
        }

        const bool bLanded = result == AttackResult::Attacked;
        RecordAttack(bWasSwinging, bLanded);
        return bLanded ? 1 : 0;
    }

    int CMuHelper::Regroup()
    {
        if (m_config.bReturnToOriginalPosition && m_iSecondsAway > m_config.iMaxSecondsAway && !HasTargetInReach())
        {
            const auto result =
                GameLogic::Automation::WalkTo(static_cast<int>(m_posOriginal.x), static_cast<int>(m_posOriginal.y));
            if (result == GameLogic::Automation::MoveResult::Walking)
            {
                return 0;
            }

            m_iSecondsAway = 0;
            m_iComboState = 0;
            m_iCurrentTarget = -1;
        }

        return 1;
    }

    bool CMuHelper::HasAssignedBuffSkill()
    {
        for (int i = 0; i < m_config.aiBuff.size(); i++)
        {
            if (m_config.aiBuff[i] != 0)
            {
                return true;
            }
        }

        return false;
    }

    ActionSkillType CMuHelper::GetHealingSkill()
    {
        std::vector<ActionSkillType> aiHealingSkills =
        {
            AT_SKILL_HEALING,
            AT_SKILL_HEALING_STR,
        };

        for (int i = 0; i < aiHealingSkills.size(); i++)
        {
            int iSkillIndex = g_pSkillList->GetSkillIndex(aiHealingSkills[i]);
            if (iSkillIndex != -1)
            {
                return aiHealingSkills[i];
            }
        }

        return AT_SKILL_UNDEFINED;
    }

    bool CMuHelper::IsSelfPositionSkill(ActionSkillType iSkill)
    {
        return GameLogic::Automation::IsSelfPositionSkill(iSkill);
    }

    ActionSkillType CMuHelper::GetDrainLifeSkill()
    {
        std::vector<ActionSkillType> aiDrainLifeSkills =
        {
            AT_SKILL_ALICE_DRAINLIFE,
            AT_SKILL_ALICE_DRAINLIFE_STR
        };

        for (int i = 0; i < aiDrainLifeSkills.size(); i++)
        {
            int iSkillIndex = g_pSkillList->GetSkillIndex(aiDrainLifeSkills[i]);
            if (iSkillIndex != -1)
            {
                return aiDrainLifeSkills[i];
            }
        }

        return AT_SKILL_UNDEFINED;
    }

    int CMuHelper::ObtainItem()
    {
        if (m_iCurrentItem == MAX_ITEMS)
        {
            m_iCurrentItem = SelectItemToObtain();
            if (m_iCurrentItem == MAX_ITEMS)
            {
                return 1;
            }

            LogObtainedItem(m_iCurrentItem);
        }

        const auto result = GameLogic::Automation::PickUpItem(m_iCurrentItem, m_iObtainingDistance);
        const PickupFollowUp::Step step = PickupFollowUp::After(result);

        switch (step.action)
        {
        case PickupFollowUp::Action::ForgetDrop:
            DeleteItem(m_iCurrentItem);
            break;
        case PickupFollowUp::Action::TryAgainLater:
            _itemsLock.lock();
            m_pickupRetries.Failed(m_iCurrentItem, NowMs());
            _itemsLock.unlock();
            m_iCurrentItem = MAX_ITEMS;
            break;
        case PickupFollowUp::Action::ChooseAgainLater:
            m_iCurrentItem = MAX_ITEMS;
            break;
        case PickupFollowUp::Action::KeepTarget:
            break;
        }

        return step.continueOtherWork ? 1 : 0;
    }

    ObtainReason CMuHelper::GetObtainReason(int iItemId)
    {
        ITEM_t* pDrop = &Items[iItemId];
        ITEM* pItem = &pDrop->Item;

        if (m_config.bPickZen && IsMoneyItem(pItem))
        {
            return ObtainReason::Zen;
        }
        if (m_config.bPickJewel && GameLogic::Items::IsJewelItem(pItem))
        {
            return ObtainReason::Jewel;
        }
        if (m_config.bPickAncient && IsAncientItem(pItem))
        {
            return ObtainReason::Ancient;
        }
        if (m_config.bPickExcellent && IsExcellentItem(pItem))
        {
            return ObtainReason::Excellent;
        }

        if (m_config.bPickExtraItems && !m_config.aExtraItems.empty())
        {
            // The player types what they see on the ground ("Silver medal"), which can differ from the item name
            // ("Box of Luck +5"): both are checked.
            const std::wstring itemName = GetItemDisplayName(pItem);
            const std::wstring groundName = GetGroundItemLabelName(&pDrop->Object, pItem);
            if (ExtraItemFilter::MatchesAny({itemName, groundName}, m_config.aExtraItems))
            {
                return ObtainReason::ExtraItem;
            }
        }

        return m_config.bPickAllItems ? ObtainReason::PickAll : ObtainReason::None;
    }

    void CMuHelper::LogPickupConfig()
    {
        mu::log::Get("gameplay")
            ->info("[MU Helper] pickup settings in use: pickAll={} pickSelected={} zen={} jewel={} excellent={} set={} "
                   "extraItems={} ({} entries) range={}",
                   m_config.bPickAllItems, m_config.bPickSelectItems, m_config.bPickZen, m_config.bPickJewel,
                   m_config.bPickExcellent, m_config.bPickAncient, m_config.bPickExtraItems,
                   m_config.aExtraItems.size(), m_config.iObtainingRange);
        mu::log::Get("gameplay")->flush();
    }

    void CMuHelper::LogObtainedItem(int iItemId)
    {
        ITEM* pItem = &Items[iItemId].Item;
        mu::log::Get("gameplay")
            ->info("[MU Helper] going to pick up '{}' (slot {}): reason={} excellentFlags={} setDiscriminator={}",
                   Core::Text::ToUtf8(GetItemDisplayName(pItem).c_str()), iItemId,
                   ObtainReasonName(GetObtainReason(iItemId)), static_cast<int>(pItem->ExcellentFlags),
                   static_cast<int>(pItem->AncientDiscriminator));
        mu::log::Get("gameplay")->flush();
    }

    void CMuHelper::AddItem(int iItemId, POINT posWhere)
    {
        _itemsLock.lock();
        m_setItems.insert(iItemId);
        m_pickupRetries.Forget(iItemId);
        _itemsLock.unlock();
    }

    void CMuHelper::DeleteItem(int iItemId)
    {
        _itemsLock.lock();
        m_setItems.erase(iItemId);
        m_pickupRetries.Forget(iItemId);
        _itemsLock.unlock();

        if (iItemId == m_iCurrentItem)
        {
            m_iCurrentItem = MAX_ITEMS;
        }
    }

    int CMuHelper::SelectItemToObtain()
    {
        std::set<int> setItems;
        {
            const std::uint64_t nowMs = NowMs();
            _itemsLock.lock();
            for (const int iItemId : m_setItems)
            {
                if (!m_pickupRetries.IsWaiting(iItemId, nowMs))
                {
                    setItems.insert(iItemId);
                }
            }
            _itemsLock.unlock();
        }

        std::vector<PickupSelection::Candidate> drops;
        for (const int iItemId : setItems)
        {
            const ObtainReason reason = GetObtainReason(iItemId);
            if (reason == ObtainReason::None)
            {
                continue;
            }

            const HuntingArea::Tile tile{static_cast<int>(Items[iItemId].Object.Position[0] / TERRAIN_SCALE),
                                         static_cast<int>(Items[iItemId].Object.Position[1] / TERRAIN_SCALE)};
            drops.push_back({iItemId, tile, reason == ObtainReason::Zen});
        }

        return PickupSelection::Choose(drops, {Hero->PositionX, Hero->PositionY}, m_config.iObtainingRange, MAX_ITEMS);
    }
}
