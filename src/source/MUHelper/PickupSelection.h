#pragma once

#include "HuntingArea.h"

#include <cstdint>
#include <map>
#include <vector>

// Which drop the MU Helper goes for next, and which ones it leaves alone for a while.
namespace MUHelper::PickupSelection
{

struct Candidate
{
    int id;
    HuntingArea::Tile tile;
    bool zen;
};

// The closest drop within `range` tiles of the character in each direction, anything else before Zen.
// Returns `none` when there is no such drop.
[[nodiscard]] int Choose(const std::vector<Candidate>& drops, HuntingArea::Tile character, int range, int none);

// Drops which could not be taken: another player's claim, a full bag or no way there. Each is tried again later,
// waiting longer after every failure.
class RetryList
{
public:
    void Failed(int id, std::uint64_t nowMs);
    [[nodiscard]] bool IsWaiting(int id, std::uint64_t nowMs) const;
    void Forget(int id);
    void Clear();

private:
    struct Entry
    {
        std::uint64_t retryAtMs;
        std::uint64_t delayMs;
    };

    std::map<int, Entry> m_entries;
};

} // namespace MUHelper::PickupSelection
