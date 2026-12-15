#include "Competition.hpp"

#include "JumpSimulation.hpp"

#include <algorithm>
#include <cmath>

namespace
{
bool haveEqualPoints(double firstPoints, double secondPoints)
{
    // Points are sums of half meters and half notes, so anything closer than this is the same score.
    constexpr double pointsTolerance = 1e-6;
    return std::abs(firstPoints - secondPoints) < pointsTolerance;
}
} // namespace

std::vector<CompetitionEntry> simulateCompetition(const std::vector<SkiJumper>& jumpers, const Hill& hill,
                                                  std::mt19937& randomEngine)
{
    std::vector<CompetitionEntry> entries;
    entries.reserve(jumpers.size());

    std::vector<double> dailyFormMeters(jumpers.size());
    for (std::size_t jumperIndex = 0; jumperIndex < jumpers.size(); ++jumperIndex)
    {
        dailyFormMeters[jumperIndex] = jumpers[jumperIndex].seasonFormMeters + generateDailyFormMeters(randomEngine);
    }

    // First round: every jumper who is still allowed to start.
    for (std::size_t jumperIndex = 0; jumperIndex < jumpers.size(); ++jumperIndex)
    {
        const SkiJumper& jumper = jumpers[jumperIndex];
        if (jumper.isBannedForDoping)
        {
            continue;
        }

        CompetitionEntry entry;
        entry.jumperIndex = static_cast<int>(jumperIndex);
        entry.firstJump = simulateSingleJump(jumper, hill, dailyFormMeters[jumperIndex], randomEngine);
        entries.push_back(entry);
    }

    // Second round: the same jumpers again. A jump with a suit disqualification already has 0 points.
    for (CompetitionEntry& entry : entries)
    {
        entry.secondJump =
            simulateSingleJump(jumpers[entry.jumperIndex], hill, dailyFormMeters[entry.jumperIndex], randomEngine);
        entry.totalPoints = entry.firstJump.totalPoints + entry.secondJump.totalPoints;
    }

    sortAndAssignPlaces(entries);
    return entries;
}

bool isEntryDisqualified(const CompetitionEntry& entry)
{
    return entry.firstJump.isDisqualified || entry.secondJump.isDisqualified;
}

void sortAndAssignPlaces(std::vector<CompetitionEntry>& entries)
{
    // stable_sort keeps the starting order for identical scores, so results stay reproducible.
    std::stable_sort(entries.begin(), entries.end(), [](const CompetitionEntry& first, const CompetitionEntry& second) {
        const bool isFirstDisqualified = isEntryDisqualified(first);
        const bool isSecondDisqualified = isEntryDisqualified(second);
        if (isFirstDisqualified != isSecondDisqualified)
        {
            return !isFirstDisqualified;
        }
        return first.totalPoints > second.totalPoints;
    });

    for (std::size_t position = 0; position < entries.size(); ++position)
    {
        CompetitionEntry& entry = entries[position];
        entry.place = static_cast<int>(position) + 1;

        if (position == 0 || isEntryDisqualified(entry))
        {
            continue;
        }
        const CompetitionEntry& previousEntry = entries[position - 1];
        if (haveEqualPoints(entry.totalPoints, previousEntry.totalPoints))
        {
            entry.place = previousEntry.place;
        }
    }
}
