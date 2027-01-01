#include "doctest.h"

#include "MUHelper/PickupSelection.h"

namespace Pickup = MUHelper::PickupSelection;
using Pickup::Candidate;
using Pickup::RetryList;

namespace
{
constexpr int None = -1;
}

TEST_CASE("the pickup area is a square, corners included")
{
    const std::vector<Candidate> corner{{7, {104, 104}, false}};
    CHECK(Pickup::Choose(corner, {100, 100}, 4, None) == 7);

    const std::vector<Candidate> outside{{7, {105, 100}, false}};
    CHECK(Pickup::Choose(outside, {100, 100}, 4, None) == None);
}

TEST_CASE("the closest drop is taken first")
{
    const std::vector<Candidate> drops{{1, {103, 100}, false}, {2, {101, 100}, false}};
    CHECK(Pickup::Choose(drops, {100, 100}, 4, None) == 2);
}

TEST_CASE("any other wanted drop comes before Zen")
{
    const std::vector<Candidate> drops{{1, {100, 100}, true}, {2, {104, 104}, false}};
    CHECK(Pickup::Choose(drops, {100, 100}, 4, None) == 2);
}

TEST_CASE("Zen is taken when nothing else is in reach")
{
    const std::vector<Candidate> drops{{1, {101, 100}, true}, {2, {110, 100}, false}};
    CHECK(Pickup::Choose(drops, {100, 100}, 4, None) == 1);
}

TEST_CASE("a failed drop is left alone for a moment and then tried again")
{
    RetryList retries;
    retries.Failed(5, 1000);
    CHECK(retries.IsWaiting(5, 1000));
    CHECK(retries.IsWaiting(5, 3999));
    CHECK_FALSE(retries.IsWaiting(5, 4000));
    CHECK_FALSE(retries.IsWaiting(6, 1000));
}

TEST_CASE("each further failure waits twice as long, up to a minute")
{
    RetryList retries;
    retries.Failed(5, 0);
    retries.Failed(5, 10000);
    CHECK(retries.IsWaiting(5, 15999));
    CHECK_FALSE(retries.IsWaiting(5, 16000));

    for (int i = 0; i < 10; ++i)
    {
        retries.Failed(5, 100000);
    }
    CHECK(retries.IsWaiting(5, 159999));
    CHECK_FALSE(retries.IsWaiting(5, 160000));
}

TEST_CASE("a new drop in the same slot starts fresh")
{
    RetryList retries;
    retries.Failed(5, 0);
    retries.Forget(5);
    CHECK_FALSE(retries.IsWaiting(5, 0));
}
