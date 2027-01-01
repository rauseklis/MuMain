#pragma once

#include "GameLogic/Automation/Pickup.h"

// What the MU Helper does after one pickup attempt.
namespace MUHelper::PickupFollowUp
{

enum class Action
{
    // Stop tracking the drop: it is gone.
    ForgetDrop,
    // Keep tracking the drop, but leave it alone for a while: the request may be refused, or there is no way there.
    TryAgainLater,
    // Keep tracking the drop, but choose the closest wanted drop again on the next tick.
    ChooseAgainLater,
    // Keep going for the same drop.
    KeepTarget,
};

struct Step
{
    Action action;
    // False while walking to the drop: hunting waits until the character arrives.
    bool continueOtherWork;
};

[[nodiscard]] constexpr Step After(GameLogic::Automation::PickupResult result)
{
    using GameLogic::Automation::PickupResult;

    switch (result)
    {
    case PickupResult::Requested:
    case PickupResult::NoPath:
        return {Action::TryAgainLater, true};
    case PickupResult::Gone:
        return {Action::ForgetDrop, true};
    case PickupResult::Approaching:
        return {Action::KeepTarget, false};
    case PickupResult::TooFar:
        return {Action::ChooseAgainLater, true};
    case PickupResult::Busy:
        return {Action::KeepTarget, true};
    }

    return {Action::ChooseAgainLater, true};
}

} // namespace MUHelper::PickupFollowUp
