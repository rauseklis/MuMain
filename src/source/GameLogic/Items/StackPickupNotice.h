#pragma once

// A pickup which joins a stack in the inventory names no item. The server sends the stack's new count right after,
// so that the message can name that item.
namespace GameLogic::Items
{
class StackPickupNotice
{
public:
    void Expect()
    {
        m_expected = true;
    }

    // Whether this change of a stack's count is the pickup to announce. Using up a potion in between is not it.
    bool Take(int oldCount, int newCount)
    {
        if (!m_expected || newCount <= oldCount)
            return false;

        m_expected = false;
        return true;
    }

private:
    bool m_expected = false;
};
} // namespace GameLogic::Items
