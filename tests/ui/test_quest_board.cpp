#include "doctest.h"

#include "UI/NewUI/Quests/QuestBoard.h"

using namespace UI::Quests::Board;

namespace
{
    constexpr std::uint32_t Quest(int number)
    {
        return (102u << 16) | static_cast<std::uint32_t>(number);
    }

    Target HitCentre(int page, int questCount, const Rect& rect)
    {
        return HitTest(page, questCount, rect.x + rect.width / 2, rect.y + rect.height / 2);
    }

    void CheckProgress(int number, int chapter, int doneInChapter, int done)
    {
        const Progress progress = ProgressAt(Quest(number));
        CHECK(progress.chapter == chapter);
        CHECK(progress.doneInChapter == doneInChapter);
        CHECK(progress.done == done);
    }
}

TEST_CASE("the next quest of the chain tells the chapter and what is done")
{
    CheckProgress(0, 1, 0, 0);      // quest 1
    CheckProgress(147, 1, 49, 49);  // quest 50
    CheckProgress(150, 2, 0, 50);   // quest 51
    CheckProgress(297, 2, 49, 99);  // quest 100
}

TEST_CASE("a quest keeps its place while it runs and when it's ready")
{
    CheckProgress(148, 1, 49, 49);
    CheckProgress(149, 1, 49, 49);
}

TEST_CASE("a quest with its active number is running")
{
    CHECK(IsRunning(Quest(43)));
    CHECK_FALSE(IsRunning(Quest(42)));
}

TEST_CASE("the pages hold every quest of the list")
{
    CHECK(PageCount(20) == 3);
    CHECK(PageCount(9) == 1);
    CHECK(PageCount(0) == 1);
    CHECK(FirstEntryOnPage(1) == 9);
}

TEST_CASE("only the next quest can be clicked")
{
    CHECK(HitCentre(0, 20, RowRect(0)) == Target::FirstRow);
    CHECK(HitCentre(0, 20, RowRect(1)) == Target::None);
    CHECK(HitCentre(1, 20, RowRect(0)) == Target::None);
    CHECK(HitCentre(0, 0, RowRect(0)) == Target::None);
}

TEST_CASE("the page buttons only work when there is a page to turn to")
{
    CHECK(HitCentre(0, 20, PreviousPageRect()) == Target::None);
    CHECK(HitCentre(0, 20, NextPageRect()) == Target::NextPage);
    CHECK(HitCentre(2, 20, NextPageRect()) == Target::None);
    CHECK(HitCentre(2, 20, PreviousPageRect()) == Target::PreviousPage);
}

TEST_CASE("farewell is always there")
{
    CHECK(HitCentre(0, 0, FarewellRect()) == Target::Farewell);
}

TEST_CASE("the number of a listed quest tells its state")
{
    CHECK_FALSE(IsComplete(Quest(43)));
    CHECK(IsComplete(Quest(44)));
    CHECK(StartOf(Quest(42)) == Quest(42));
    CHECK(StartOf(Quest(43)) == Quest(42));
    CHECK(StartOf(Quest(44)) == Quest(42));
}

TEST_CASE("no quest of the chain is taken for the finished marker")
{
    // Quest 86 is offered as number 255, which the older quests use for "finished".
    for (int number = 0; number < ChainLength * NumbersPerQuest; ++number)
    {
        CHECK_FALSE(IsFinishedMarker(Quest(number)));
    }

    CHECK(IsFinishedMarker((1u << 16) | 0x00FFu));
    CHECK_FALSE(IsFinishedMarker((1u << 16) | 3u));
}

TEST_CASE("the list ends with the chapter of the next quest")
{
    std::uint32_t list[] = { Quest(141), Quest(144), Quest(147), Quest(150), Quest(153) }; // 48 to 52
    CHECK(KeepCurrentChapter(list, 5) == 3);
    CHECK(list[2] == Quest(147));
    CHECK(KeepCurrentChapter(list, 0) == 0);
}

TEST_CASE("each tab lists its own line")
{
    namespace Board = UI::Quests::Board;
    constexpr std::uint32_t chain = 102u << 16;
    constexpr std::uint32_t events = 103u << 16;
    const std::uint32_t received[] = {chain | 148, chain | 151, events | 1, events | 4};

    std::uint32_t shown[4] = {received[0], received[1], received[2], received[3]};
    REQUIRE(Board::KeepTab(shown, 4, Board::Tab::Events) == 2);
    CHECK(shown[0] == (events | 1));
    CHECK(shown[1] == (events | 4));

    std::uint32_t chapter[4] = {received[0], received[1], received[2], received[3]};
    // quest 50 closes chapter 1, quest 51 already belongs to chapter 2
    REQUIRE(Board::KeepTab(chapter, 4, Board::Tab::Chain) == 1);
    CHECK(chapter[0] == (chain | 148));
}

TEST_CASE("the tabs can be clicked, also when a tab is empty")
{
    namespace Board = UI::Quests::Board;
    const auto chain = Board::TabRect(Board::Tab::Chain);
    const auto events = Board::TabRect(Board::Tab::Events);
    CHECK(Board::HitTest(0, 0, chain.x, chain.y) == Board::Target::ChainTab);
    CHECK(Board::HitTest(0, 9, events.x, events.y) == Board::Target::EventsTab);
    CHECK(chain.x + chain.width <= events.x);
}
