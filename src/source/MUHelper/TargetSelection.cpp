#include "TargetSelection.h"

#include <tuple>

namespace MUHelper
{
namespace
{
bool IsEligible(const TargetCandidate& candidate, TargetRules rules)
{
    return candidate.insideArea || (rules.longRangeCounterAttack && candidate.attackingHero);
}

// Smaller is better.
auto Rank(const TargetCandidate& candidate, TargetRules rules)
{
    const bool attacker = rules.selfDefense && candidate.attackingHero;
    return std::make_tuple(!candidate.insideArea, !attacker, candidate.distance, candidate.key);
}
} // namespace

int ChooseTarget(std::span<const TargetCandidate> candidates, int currentKey, TargetRules rules)
{
    const TargetCandidate* current = nullptr;
    const TargetCandidate* best = nullptr;
    const TargetCandidate* bestInReach = nullptr;

    for (const TargetCandidate& candidate : candidates)
    {
        if (!IsEligible(candidate, rules))
        {
            continue;
        }

        if (candidate.key == currentKey)
        {
            current = &candidate;
        }

        if (best == nullptr || Rank(candidate, rules) < Rank(*best, rules))
        {
            best = &candidate;
        }

        if (candidate.inReach && (bestInReach == nullptr || Rank(candidate, rules) < Rank(*bestInReach, rules)))
        {
            bestInReach = &candidate;
        }
    }

    if (current != nullptr)
    {
        return (current->inReach || bestInReach == nullptr) ? current->key : bestInReach->key;
    }

    return best != nullptr ? best->key : -1;
}

void TimedKeys::Add(int key, std::uint64_t untilMs)
{
    m_until[key] = untilMs;
}

void TimedKeys::Remove(int key)
{
    m_until.erase(key);
}

void TimedKeys::Clear()
{
    m_until.clear();
}

bool TimedKeys::Contains(int key, std::uint64_t nowMs) const
{
    const auto found = m_until.find(key);
    return found != m_until.end() && nowMs < found->second;
}
} // namespace MUHelper
