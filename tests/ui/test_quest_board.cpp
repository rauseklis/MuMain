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

    Target HitCentre(int page, int questCount, const Rect& rect, std::uint32_t firstQuest = Quest(0))
    {
        return HitTest(page, questCount, firstQuest, rect.x + rect.width / 2, rect.y + rect.height / 2);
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

TEST_CASE("the bonus is listed above the quest of the chain")
{
    std::uint32_t list[] = { Quest(0), Bonus(147), Quest(3) };
    PutBonusFirst(list, 3);
    CHECK(list[0] == Bonus(147));
    CHECK(list[1] == Quest(0));
    CHECK(list[2] == Quest(3));

    std::uint32_t without[] = { Quest(0), Quest(3) };
    PutBonusFirst(without, 2);
    CHECK(without[0] == Quest(0));

    std::uint32_t only[] = { Bonus(147), Quest(3) };
    PutBonusFirst(only, 1);
    CHECK(only[0] == Bonus(147));
}

TEST_CASE("the list only keeps the quests of the map of the next quest")
{
    // The last two of the first map, then two of the second; the bonus on top belongs to Kalima.
    std::uint32_t list[] = { Bonus(147), Quest(24), Quest(27), Quest(30), Quest(33) };
    CHECK(KeepCurrentMap(list, 5) == 3);
    CHECK(list[0] == Bonus(147));
    CHECK(list[1] == Quest(24));
    CHECK(list[2] == Quest(27));

    std::uint32_t without[] = { Quest(31), Quest(33), Quest(60) };
    CHECK(KeepCurrentMap(without, 3) == 2);
    CHECK(without[1] == Quest(33));

    std::uint32_t only[] = { Bonus(147) };
    CHECK(KeepCurrentMap(only, 1) == 1);
    CHECK(KeepCurrentMap(only, 0) == 0);
}

TEST_CASE("below the bonus the quest of the chain can be clicked too")
{
    CHECK(HitCentre(0, 20, RowRect(1), Bonus(147)) == Target::SecondRow);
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
