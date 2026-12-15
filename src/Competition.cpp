#include "Competition.hpp"

#include "JumpSimulation.hpp"

std::vector<CompetitionEntry> simulateCompetition(const std::vector<SkiJumper>& jumpers, const Hill& hill,
                                                  std::mt19937& randomEngine)
{
    std::vector<CompetitionEntry> entries;
    entries.reserve(jumpers.size());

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
        entry.firstJump = simulateSingleJump(jumper, hill, randomEngine);
        entries.push_back(entry);
    }

    // Second round: the same jumpers again. A jump with a suit disqualification already has 0 points,
    // and windCompensation stays out of the score because wind only changes the distance.
    for (CompetitionEntry& entry : entries)
    {
        entry.secondJump = simulateSingleJump(jumpers[entry.jumperIndex], hill, randomEngine);
        entry.totalPoints = entry.firstJump.totalPoints + entry.secondJump.totalPoints;
    }
    return entries;
}
