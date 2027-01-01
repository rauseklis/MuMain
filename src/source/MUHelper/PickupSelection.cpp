#include "PickupSelection.h"

#include <algorithm>
#include <tuple>

namespace MUHelper::PickupSelection
{

namespace
{
constexpr std::uint64_t FirstDelayMs = 3000;
constexpr std::uint64_t LongestDelayMs = 60000;
} // namespace

int Choose(const std::vector<Candidate>& drops, HuntingArea::Tile character, int range, int none)
{
    int chosen = none;
    std::tuple<bool, int> best{};

    for (const Candidate& drop : drops)
    {
        if (!HuntingArea::Contains(character, range, drop.tile))
        {
            continue;
        }

        const std::tuple<bool, int> rank{drop.zen, HuntingArea::Distance(character, drop.tile)};
        if (chosen == none || rank < best)
        {
            chosen = drop.id;
            best = rank;
        }
    }

    return chosen;
}

void RetryList::Failed(int id, std::uint64_t nowMs)
{
    const auto found = m_entries.find(id);
    const std::uint64_t delayMs =
        found == m_entries.end() ? FirstDelayMs : std::min(found->second.delayMs * 2, LongestDelayMs);
    m_entries[id] = {nowMs + delayMs, delayMs};
}

bool RetryList::IsWaiting(int id, std::uint64_t nowMs) const
{
    const auto found = m_entries.find(id);
    return found != m_entries.end() && nowMs < found->second.retryAtMs;
}

void RetryList::Forget(int id)
{
    m_entries.erase(id);
}

void RetryList::Clear()
{
    m_entries.clear();
}

} // namespace MUHelper::PickupSelection
