#include "doctest.h"

#include "UI/NewUI/Quests/QuestBoard.h"

using namespace UI::Quests::Board;

namespace
{
    constexpr std::uint32_t Quest(int number)
    {
        return (100u << 16) | static_cast<std::uint32_t>(number);
    }

    Target HitCentre(int page, int questCount, const Rect& rect)
    {
        return HitTest(page, questCount, rect.x + rect.width / 2, rect.y + rect.height / 2);
    }
}

TEST_CASE("the progress follows from the number of the next quest")
{
    CHECK(ProgressAt(Quest(0)).done == 0);
    CHECK(ProgressAt(Quest(1)).done == 0);
    CHECK(ProgressAt(Quest(42)).done == 14);
    CHECK(ProgressAt(Quest(42)).stage == 2);
    CHECK(ProgressAt(Quest(42)).doneInStage == 4);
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
    CHECK(HitCentre(0, 20, RowRect(0)) == Target::NextQuest);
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
