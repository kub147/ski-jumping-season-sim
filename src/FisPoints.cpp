#include "FisPoints.hpp"

#include <array>

namespace
{
constexpr std::array<int, 30> fisPointsTable = {
    100, 80, 60, 50, 45, 40, 36, 32, 29, 26,
    24,  22, 20, 18, 16, 15, 14, 13, 12, 11,
    10,  9,  8,  7,  6,  5,  4,  3,  2,  1};
}

int fisPointsForPlace(int place)
{
    if (place < 1 || place > static_cast<int>(fisPointsTable.size()))
    {
        return 0;
    }
    return fisPointsTable[place - 1];
}
