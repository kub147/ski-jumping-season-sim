#pragma once

#include <vector>

struct JumperStatistics
{
    int crystalGlobeWins = 0;
    int podiumFinishes = 0;
    int topTenFinishes = 0;
    int fourHillsTournamentWins = 0;
};

struct SeasonStatistics
{
    int numberOfSimulatedSeasons = 0;
    std::vector<JumperStatistics> statisticsPerJumper;
};

inline double calculateProbabilityPercent(int numberOfSuccesses, int numberOfSeasons)
{
    if (numberOfSeasons <= 0)
    {
        return 0.0;
    }
    return 100.0 * numberOfSuccesses / numberOfSeasons;
}
