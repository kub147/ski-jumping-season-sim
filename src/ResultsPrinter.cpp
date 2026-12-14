#include "ResultsPrinter.hpp"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <string>

void printProbabilityTable(const std::vector<SkiJumper>& jumpers, const SeasonStatistics& statistics)
{
    std::vector<std::size_t> jumperOrder(jumpers.size());
    std::iota(jumperOrder.begin(), jumperOrder.end(), 0);
    std::sort(jumperOrder.begin(), jumperOrder.end(), [&](std::size_t first, std::size_t second) {
        const JumperStatistics& firstStatistics = statistics.statisticsPerJumper[first];
        const JumperStatistics& secondStatistics = statistics.statisticsPerJumper[second];
        if (firstStatistics.crystalGlobeWins != secondStatistics.crystalGlobeWins)
        {
            return firstStatistics.crystalGlobeWins > secondStatistics.crystalGlobeWins;
        }
        return firstStatistics.podiumFinishes > secondStatistics.podiumFinishes;
    });

    const int seasons = statistics.numberOfSimulatedSeasons;
    std::cout << "\nResults after " << seasons << " simulated seasons\n\n";
    std::cout << std::left << std::setw(4) << "#" << std::setw(28) << "Jumper" << std::setw(6) << "Nat"
              << std::right << std::setw(10) << "Globe %" << std::setw(10) << "Podium %" << std::setw(10)
              << "Top10 %" << std::setw(10) << "TCS %" << "\n";
    std::cout << std::string(78, '-') << "\n";

    int rank = 1;
    std::cout << std::fixed << std::setprecision(2);
    for (std::size_t jumperIndex : jumperOrder)
    {
        const SkiJumper& jumper = jumpers[jumperIndex];
        const JumperStatistics& jumperStatistics = statistics.statisticsPerJumper[jumperIndex];
        std::cout << std::left << std::setw(4) << rank++ << std::setw(28)
                  << (jumper.firstName + " " + jumper.lastName) << std::setw(6) << jumper.country << std::right
                  << std::setw(10) << calculateProbabilityPercent(jumperStatistics.crystalGlobeWins, seasons)
                  << std::setw(10) << calculateProbabilityPercent(jumperStatistics.podiumFinishes, seasons)
                  << std::setw(10) << calculateProbabilityPercent(jumperStatistics.topTenFinishes, seasons)
                  << std::setw(10) << calculateProbabilityPercent(jumperStatistics.fourHillsTournamentWins, seasons)
                  << "\n";
    }
}
