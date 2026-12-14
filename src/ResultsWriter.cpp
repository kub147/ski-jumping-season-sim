#include "ResultsWriter.hpp"

#include <fstream>
#include <stdexcept>

void writeResultsToCsv(const std::string& filePath, const std::vector<SkiJumper>& jumpers,
                       const SeasonStatistics& statistics)
{
    std::ofstream outputFile(filePath);
    if (!outputFile)
    {
        throw std::runtime_error("Cannot write to file: " + filePath);
    }

    const int seasons = statistics.numberOfSimulatedSeasons;
    outputFile << "firstName;lastName;country;crystalGlobePercent;podiumPercent;topTenPercent;fourHillsPercent\n";
    for (std::size_t jumperIndex = 0; jumperIndex < jumpers.size(); ++jumperIndex)
    {
        const SkiJumper& jumper = jumpers[jumperIndex];
        const JumperStatistics& jumperStatistics = statistics.statisticsPerJumper[jumperIndex];
        outputFile << jumper.firstName << ';' << jumper.lastName << ';' << jumper.country << ';'
                   << calculateProbabilityPercent(jumperStatistics.crystalGlobeWins, seasons) << ';'
                   << calculateProbabilityPercent(jumperStatistics.podiumFinishes, seasons) << ';'
                   << calculateProbabilityPercent(jumperStatistics.topTenFinishes, seasons) << ';'
                   << calculateProbabilityPercent(jumperStatistics.fourHillsTournamentWins, seasons) << '\n';
    }
}
