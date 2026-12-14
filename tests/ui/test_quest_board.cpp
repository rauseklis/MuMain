#include "doctest.h"

#include "UI/NewUI/Quests/QuestBoard.h"

using namespace UI::Quests::Board;

namespace
{
    constexpr std::uint32_t Quest(int number)
    {
        return (100u << 16) | static_cast<std::uint32_t>(number);
    }

    constexpr std::uint32_t Bonus(int number)
    {
        return (101u << 16) | static_cast<std::uint32_t>(number);
    }

    Target HitCentre(int page, int questCount, const Rect& rect, std::uint32_t secondQuest = Quest(3))
    {
        return HitTest(page, questCount, secondQuest, rect.x + rect.width / 2, rect.y + rect.height / 2);
    }
}

TEST_CASE("the number of a quest tells its map and its place on it")
{
    CHECK(BlockOf(Quest(121)) == 4); // the first quest of Kalima 1
    CHECK(InBlock(Quest(121)) == 0);
    CHECK(InBlock(Quest(42)) == 4);
    CHECK(WorldOfBlock(0) == 2);
    CHECK(WorldOfBlock(22) == 57);
    CHECK(WorldOfBlock(23) == -1);
}

TEST_CASE("the progress only counts the maps of the character's resets")
{
    CHECK(ProgressAt(Quest(0), 0, true).done == 0);
    CHECK(ProgressAt(Quest(0), 0, true).total == 60);
    CHECK(ProgressAt(Quest(42), 0, true).done == 14);
    CHECK(ProgressAt(Quest(42), 0, true).doneInBlock == 4);
    CHECK(ProgressAt(Quest(42), 0, true).inBlock == 10);
    // Reset 1 skips Kalima 1 and the weak half of Tarkan: after four maps comes Kalima 2.
    CHECK(ProgressAt(Quest(180), 1, true).done == 40);
    CHECK(ProgressAt(Quest(180), 1, true).total == 60);
    CHECK(ProgressAt(Quest(180), 1, true).inBlock == 10);
    CHECK(ProgressAt(Quest(210), 1, true).done == 49);
    CHECK(ProgressAt(Quest(0), 20, true).total == 140);
    CHECK(ProgressAt(Quest(0), 200, true).total == 140);
}

TEST_CASE("the bonus quest counts once it isn't offered anymore")
{
    // Done before the chain even started.
    CHECK(ProgressAt(Quest(0), 0, false).done == 1);
    CHECK(ProgressAt(Quest(0), 0, false).doneInBlock == 0);
    // While on its map, and after it.
    CHECK(ProgressAt(Quest(180), 1, false).doneInBlock == 1);
    CHECK(ProgressAt(Quest(210), 1, false).done == 50);
}

TEST_CASE("with only the bonus left the chain is complete")
{
    const Progress progress = ProgressAt(Bonus(147), 0, true);
    CHECK(progress.done == progress.total - 1);
    CHECK(progress.inBlock == 10);
    CHECK(progress.doneInBlock == 9);
}

TEST_CASE("the bonus in the second row can be clicked")
{
    CHECK(HitCentre(0, 20, RowRect(1), Bonus(147)) == Target::BonusQuest);
    CHECK(HitCentre(1, 20, RowRect(1), Bonus(147)) == Target::None);
    CHECK(HitCentre(0, 1, RowRect(1), Bonus(147)) == Target::None);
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
