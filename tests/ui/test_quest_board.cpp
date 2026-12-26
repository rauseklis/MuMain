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
