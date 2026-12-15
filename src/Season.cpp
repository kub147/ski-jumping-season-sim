#include "Season.hpp"

#include "Competition.hpp"
#include "FisPoints.hpp"

void awardFisPoints(const std::vector<CompetitionEntry>& entries, std::vector<SkiJumper>& jumpers)
{
    for (const CompetitionEntry& entry : entries)
    {
        if (isEntryDisqualified(entry))
        {
            continue;
        }
        jumpers[entry.jumperIndex].seasonPoints += fisPointsForPlace(entry.place);
    }
}
