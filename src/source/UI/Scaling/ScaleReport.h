#pragma once

#include <string>

namespace UI::Scaling
{
// One line describing every scale the interface uses at this window size, for the log: lets the owner compare
// what the game computed with what is on screen after each resolution change.
std::string DescribeScales(int windowWidth, int windowHeight);
} // namespace UI::Scaling
