#pragma once

#include "Statistics.hpp"
#include "Types.hpp"

#include <vector>

// Call after every simulated season: counts the Crystal Globe (1st overall), podium (top 3),
// top 10 and Four Hills win of every jumper and the number of simulated seasons.
void updateStatistics(const std::vector<SkiJumper>& jumpers, SeasonStatistics& statistics);

// Simulates numberOfSeasons seasons on a copy of the jumpers and collects the statistics.
// The same seed always gives the same results.
SeasonStatistics runMonteCarlo(const std::vector<SkiJumper>& jumpers, const std::vector<Hill>& hills,
                               int numberOfSeasons, unsigned int seed);
