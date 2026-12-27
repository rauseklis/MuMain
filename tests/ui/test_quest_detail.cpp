#include "doctest.h"

#include "UI/NewUI/Quests/QuestDetail.h"

using namespace UI::Quests;

namespace
{
    constexpr std::uint32_t Quest(int number)
    {
        return (102u << 16) | static_cast<std::uint32_t>(number);
    }

    Detail::Target HitCentre(Detail::Status status, const Board::Rect& rect)
    {
        return Detail::HitTest(status, rect.x + rect.width / 2, rect.y + rect.height / 2);
    }
}

TEST_CASE("a running quest is complete when its objectives are met")
{
    CHECK(Detail::StatusOf(Quest(42), false) == Detail::Status::Available);
    CHECK(Detail::StatusOf(Quest(42), true) == Detail::Status::Available);
    CHECK(Detail::StatusOf(Quest(43), false) == Detail::Status::Ongoing);
    CHECK(Detail::StatusOf(Quest(43), true) == Detail::Status::Complete);
}

TEST_CASE("an ongoing quest has nothing to press but back")
{
    CHECK(HitCentre(Detail::Status::Available, Detail::ActionRect()) == Detail::Target::Accept);
    CHECK(HitCentre(Detail::Status::Complete, Detail::ActionRect()) == Detail::Target::Claim);
    CHECK(HitCentre(Detail::Status::Ongoing, Detail::ActionRect()) == Detail::Target::None);
    CHECK(HitCentre(Detail::Status::Ongoing, Detail::BackRect()) == Detail::Target::Back);
}

TEST_CASE("the rewards follow below the objectives and stay above the button")
{
    CHECK(Detail::RewardsRect(1, 2, 0).y > Detail::ObjectivesRect(1).y + Detail::ObjectivesRect(1).height);
    const auto full = Detail::RewardsRect(2, 3, Detail::MaximumItemRewards);
    CHECK(full.y + full.height <= Detail::ActionRect().y);
}

TEST_CASE("large reward values are grouped")
{
    CHECK(Detail::Grouped(0) == L"0");
    CHECK(Detail::Grouped(400) == L"400");
    CHECK(Detail::Grouped(4800) == L"4,800");
    CHECK(Detail::Grouped(1270900) == L"1,270,900");
}

TEST_CASE("an event goal reads as that level or higher")
{
    CHECK(Detail::EventText(L"Blood Castle", 0) == L"Win Blood Castle");
    CHECK(Detail::EventText(L"Blood Castle", 1) == L"Win Blood Castle");
    CHECK(Detail::EventText(L"Devil Square", 3) == L"Win Devil Square 3+");
}

TEST_CASE("a goal is met once the required number is reached")
{
    CHECK_FALSE(Detail::IsMet(2, 3));
    CHECK(Detail::IsMet(3, 3));
    CHECK(Detail::IsMet(4, 3));
}

TEST_CASE("five rewards of a story quest stay above the button")
{
    const auto table = Detail::RewardsRect(1, 4, 1);
    CHECK(table.y + table.height <= Detail::ActionRect().y);
}

TEST_CASE("the quest log reads an event goal like the quest window")
{
    CHECK(Detail::EventProgressText(L"Blood Castle", 1, 0, 2) == L"Win Blood Castle: 0/2");
    CHECK(Detail::EventProgressText(L"Devil Square", 3, 5, 2) == L"Win Devil Square 3+: 2/2");
}
