#include "doctest.h"

#include "MUHelper/TargetSelection.h"

#include <array>

using MUHelper::ChooseTarget;
using MUHelper::TargetCandidate;
using MUHelper::TargetRules;

namespace
{
constexpr TargetRules Defending{true, false};
constexpr TargetRules Plain{false, false};
constexpr TargetRules LongRange{true, true};

// key, distance, inside the area, attacking the hero, within reach
constexpr TargetCandidate Near{1, 1, true, false, true};
constexpr TargetCandidate Far{2, 5, true, false, false};
constexpr TargetCandidate FarAttacker{3, 4, true, true, false};
constexpr TargetCandidate NearAttacker{4, 1, true, true, true};
constexpr TargetCandidate Outsider{5, 9, false, true, false};
} // namespace

TEST_CASE("the nearest monster is chosen, including one which never moved")
{
    const std::array candidates{Far, Near};
    CHECK(ChooseTarget(candidates, -1, Plain) == Near.key);
}

TEST_CASE("nothing to fight gives no target")
{
    CHECK(ChooseTarget({}, -1, Defending) == -1);
    CHECK(ChooseTarget({}, 7, Defending) == -1);
}

TEST_CASE("a target within reach is kept while other monsters attack")
{
    const std::array candidates{Near, NearAttacker, FarAttacker};
    CHECK(ChooseTarget(candidates, Near.key, Defending) == Near.key);
}

TEST_CASE("a monster within reach replaces a target which still has to be walked to")
{
    const std::array candidates{Far, Near};
    CHECK(ChooseTarget(candidates, Far.key, Defending) == Near.key);
}

TEST_CASE("the walk to a target goes on while nothing is within reach")
{
    const std::array candidates{Far, FarAttacker};
    CHECK(ChooseTarget(candidates, Far.key, Defending) == Far.key);
}

TEST_CASE("self defense prefers an attacker when a new target is chosen")
{
    const std::array candidates{Near, FarAttacker};
    CHECK(ChooseTarget(candidates, -1, Defending) == FarAttacker.key);
    CHECK(ChooseTarget(candidates, -1, Plain) == Near.key);
}

TEST_CASE("monsters outside the area count only as attackers with long-range counter attack")
{
    const std::array candidates{Outsider};
    CHECK(ChooseTarget(candidates, -1, Defending) == -1);
    CHECK(ChooseTarget(candidates, -1, LongRange) == Outsider.key);
    CHECK(ChooseTarget(candidates, Outsider.key, Defending) == -1);
}

TEST_CASE("a monster of the area comes before an attacker far outside it")
{
    const std::array candidates{Outsider, Far};
    CHECK(ChooseTarget(candidates, -1, LongRange) == Far.key);
}

TEST_CASE("remembered keys run out")
{
    MUHelper::TimedKeys keys;
    keys.Add(8, 1000);
    CHECK(keys.Contains(8, 999));
    CHECK_FALSE(keys.Contains(8, 1000));
    CHECK_FALSE(keys.Contains(9, 0));

    keys.Add(8, 2000);
    keys.Remove(8);
    CHECK_FALSE(keys.Contains(8, 0));
}
