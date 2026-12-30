#pragma once

#include <cstdint>
#include <map>
#include <span>

// Which monster the MU Helper fights. The candidates are read from the characters in view on every step, so a monster
// which stands still next to the hero counts as much as one which just appeared.
namespace MUHelper
{
// How long a monster counts as attacking the hero after its last attack on the hero.
inline constexpr std::uint64_t AttackerMemoryMs = 4000;
// How long a monster which could not be reached is left alone.
inline constexpr std::uint64_t UnreachableMemoryMs = 3000;

struct TargetCandidate
{
    int key;
    // Tiles from the hero.
    int distance;
    bool insideArea;
    bool attackingHero;
    // Close enough to be hit without walking.
    bool inReach;
};

struct TargetRules
{
    bool selfDefense;
    bool longRangeCounterAttack;
};

// The key of the monster to fight, or -1 when there is none.
// The current target is kept while it is within reach. While the hero still has to walk to it, a monster which is
// already within reach is taken instead. A new target is the nearest attacker (with Self Defense on), otherwise the
// nearest monster of the hunting area. Monsters outside the area count only when they attack the hero and Long-Range
// Counter Attack is on.
[[nodiscard]] int ChooseTarget(std::span<const TargetCandidate> candidates, int currentKey, TargetRules rules);

// Keys which are remembered for a while: the monsters attacking the hero, and the ones which could not be reached.
class TimedKeys
{
public:
    void Add(int key, std::uint64_t untilMs);
    void Remove(int key);
    void Clear();
    [[nodiscard]] bool Contains(int key, std::uint64_t nowMs) const;

private:
    std::map<int, std::uint64_t> m_until;
};
} // namespace MUHelper
