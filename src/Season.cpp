#include "Season.hpp"

#include "Competition.hpp"
#include "FisPoints.hpp"
#include "JumpSimulation.hpp"

#include <utility>

namespace
{
template <typename PointsGetter>
std::vector<int> calculateStandingsPlaces(const std::vector<SkiJumper>& jumpers, PointsGetter getPoints)
{
    std::vector<int> places(jumpers.size(), 0);
    for (std::size_t jumperIndex = 0; jumperIndex < jumpers.size(); ++jumperIndex)
    {
        const SkiJumper& jumper = jumpers[jumperIndex];
        if (jumper.isBannedForDoping)
        {
            continue;
        }

        int jumpersAhead = 0;
        for (const SkiJumper& otherJumper : jumpers)
        {
            if (!otherJumper.isBannedForDoping && getPoints(otherJumper) > getPoints(jumper))
            {
                ++jumpersAhead;
            }
        }
        places[jumperIndex] = jumpersAhead + 1;
    }
    return places;
}
} // namespace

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

std::vector<int> runDopingControls(const std::vector<CompetitionEntry>& entries, const std::vector<SkiJumper>& jumpers,
                                   std::mt19937& randomEngine)
{
    std::vector<int> caughtJumperIndices;
    for (const CompetitionEntry& entry : entries)
    {
        // Always false for clean jumpers, so everybody can be controlled.
        if (isCaughtOnDopingControl(jumpers[entry.jumperIndex], randomEngine))
        {
            caughtJumperIndices.push_back(entry.jumperIndex);
        }
    }
    return caughtJumperIndices;
}

void applyDopingBans(const std::vector<int>& caughtJumperIndices, std::vector<CompetitionEntry>& entries,
                     std::vector<SkiJumper>& jumpers)
{
    if (caughtJumperIndices.empty())
    {
        return;
    }

    for (int jumperIndex : caughtJumperIndices)
    {
        SkiJumper& jumper = jumpers[jumperIndex];
        jumper.isBannedForDoping = true;
        jumper.seasonPoints = 0;
        jumper.fourHillsTotalPoints = 0.0;
    }

    std::erase_if(entries,
                  [&](const CompetitionEntry& entry) { return jumpers[entry.jumperIndex].isBannedForDoping; });
    sortAndAssignPlaces(entries);
}

void updateFourHillsStandings(const std::vector<CompetitionEntry>& entries, const Hill& hill,
                              std::vector<SkiJumper>& jumpers)
{
    if (!hill.isFourHillsTournament)
    {
        return;
    }

    for (const CompetitionEntry& entry : entries)
    {
        if (isEntryDisqualified(entry))
        {
            continue;
        }
        jumpers[entry.jumperIndex].fourHillsTotalPoints += entry.totalPoints;
    }
}

void resetSeasonState(std::vector<SkiJumper>& jumpers)
{
    for (SkiJumper& jumper : jumpers)
    {
        jumper.seasonPoints = 0;
        jumper.fourHillsTotalPoints = 0.0;
        jumper.isBannedForDoping = false;
    }
}

void drawSeasonForm(std::vector<SkiJumper>& jumpers, std::mt19937& randomEngine)
{
    constexpr double seasonFormStandardDeviationMeters = 6.0;

    std::normal_distribution<double> seasonFormDistribution(0.0, seasonFormStandardDeviationMeters);
    for (SkiJumper& jumper : jumpers)
    {
        jumper.seasonFormMeters = seasonFormDistribution(randomEngine);
    }
}

void simulateSeason(std::vector<SkiJumper>& jumpers, const std::vector<Hill>& hills, std::mt19937& randomEngine,
                    std::vector<std::vector<CompetitionEntry>>* competitionResults)
{
    resetSeasonState(jumpers);
    drawSeasonForm(jumpers, randomEngine);
    if (competitionResults != nullptr)
    {
        competitionResults->clear();
    }

    for (const Hill& hill : hills)
    {
        std::vector<CompetitionEntry> entries = simulateCompetition(jumpers, hill, randomEngine);

        const std::vector<int> caughtJumperIndices = runDopingControls(entries, jumpers, randomEngine);
        applyDopingBans(caughtJumperIndices, entries, jumpers);

        awardFisPoints(entries, jumpers);
        updateFourHillsStandings(entries, hill, jumpers);

        if (competitionResults != nullptr)
        {
            competitionResults->push_back(std::move(entries));
        }
    }
}

std::vector<int> calculateOverallPlaces(const std::vector<SkiJumper>& jumpers)
{
    return calculateStandingsPlaces(jumpers, [](const SkiJumper& jumper) { return jumper.seasonPoints; });
}

std::vector<int> calculateFourHillsPlaces(const std::vector<SkiJumper>& jumpers)
{
    return calculateStandingsPlaces(jumpers, [](const SkiJumper& jumper) { return jumper.fourHillsTotalPoints; });
}
