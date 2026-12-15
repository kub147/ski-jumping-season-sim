#include "MonteCarlo.hpp"

#include "Season.hpp"

#include <random>

void updateStatistics(const std::vector<SkiJumper>& jumpers, SeasonStatistics& statistics)
{
    constexpr int crystalGlobePlace = 1;
    constexpr int lastPodiumPlace = 3;
    constexpr int lastTopTenPlace = 10;

    statistics.statisticsPerJumper.resize(jumpers.size());
    const std::vector<int> overallPlaces = calculateOverallPlaces(jumpers);
    const std::vector<int> fourHillsPlaces = calculateFourHillsPlaces(jumpers);

    for (std::size_t jumperIndex = 0; jumperIndex < jumpers.size(); ++jumperIndex)
    {
        const int overallPlace = overallPlaces[jumperIndex];
        if (overallPlace == 0)
        {
            // Banned for doping, so not classified this season.
            continue;
        }

        JumperStatistics& jumperStatistics = statistics.statisticsPerJumper[jumperIndex];
        if (overallPlace == crystalGlobePlace)
        {
            ++jumperStatistics.crystalGlobeWins;
        }
        if (overallPlace <= lastPodiumPlace)
        {
            ++jumperStatistics.podiumFinishes;
        }
        if (overallPlace <= lastTopTenPlace)
        {
            ++jumperStatistics.topTenFinishes;
        }

        // Without Four Hills competitions in the calendar everybody has 0 points and nobody wins.
        const bool hasFourHillsPoints = jumpers[jumperIndex].fourHillsTotalPoints > 0.0;
        if (fourHillsPlaces[jumperIndex] == 1 && hasFourHillsPoints)
        {
            ++jumperStatistics.fourHillsTournamentWins;
        }
    }

    ++statistics.numberOfSimulatedSeasons;
}

SeasonStatistics runMonteCarlo(const std::vector<SkiJumper>& jumpers, const std::vector<Hill>& hills,
                               int numberOfSeasons, unsigned int seed)
{
    std::mt19937 randomEngine(seed);
    // Seasons change points and bans, so the caller's jumpers stay untouched.
    std::vector<SkiJumper> seasonJumpers = jumpers;

    SeasonStatistics statistics;
    statistics.statisticsPerJumper.resize(jumpers.size());

    for (int seasonNumber = 0; seasonNumber < numberOfSeasons; ++seasonNumber)
    {
        simulateSeason(seasonJumpers, hills, randomEngine);
        updateStatistics(seasonJumpers, statistics);
    }
    return statistics;
}
