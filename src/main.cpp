#include "CommandLineOptions.hpp"
#include "Competition.hpp"
#include "DataLoader.hpp"
#include "MonteCarlo.hpp"
#include "ResultsPrinter.hpp"
#include "ResultsWriter.hpp"
#include "Season.hpp"

#include <algorithm>
#include <exception>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace
{
using CompetitionResults = std::vector<std::vector<CompetitionEntry>>;

std::string getFullName(const SkiJumper& jumper)
{
    return jumper.firstName + " " + jumper.lastName;
}

std::string formatPoints(double points)
{
    std::ostringstream formattedPoints;
    formattedPoints << std::fixed << std::setprecision(1) << points;
    return formattedPoints.str();
}

void printCompetitionWinners(const CompetitionResults& competitionResults, const std::vector<Hill>& hills,
                             const std::vector<SkiJumper>& jumpers)
{
    std::cout << "\nCompetition winners\n" << std::string(78, '-') << "\n";
    for (std::size_t competitionIndex = 0; competitionIndex < competitionResults.size(); ++competitionIndex)
    {
        const Hill& hill = hills[competitionIndex];
        const std::string competitionName = hill.city + (hill.isFourHillsTournament ? " (TCS)" : "");

        // Equal totals share the first place, so a competition can have more than one winner.
        std::string winnerNames;
        double winningPoints = 0.0;
        for (const CompetitionEntry& entry : competitionResults[competitionIndex])
        {
            if (entry.place != 1 || isEntryDisqualified(entry))
            {
                break;
            }
            if (!winnerNames.empty())
            {
                winnerNames += " / ";
            }
            winnerNames += getFullName(jumpers[entry.jumperIndex]);
            winningPoints = entry.totalPoints;
        }

        std::cout << std::right << std::setw(3) << competitionIndex + 1 << ". " << std::left << std::setw(30)
                  << competitionName;
        if (winnerNames.empty())
        {
            std::cout << "no classified jumpers\n";
            continue;
        }
        std::cout << std::setw(28) << winnerNames << std::right << std::setw(8) << formatPoints(winningPoints)
                  << " pts\n";
    }
}

template <typename PointsFormatter>
void printStandings(const std::string& title, const std::vector<SkiJumper>& jumpers, const std::vector<int>& places,
                    PointsFormatter formatJumperPoints)
{
    // Place 0 means not classified (banned for doping), so those jumpers go to the end.
    const auto getSortPlace = [&](std::size_t jumperIndex) {
        return places[jumperIndex] == 0 ? std::numeric_limits<int>::max() : places[jumperIndex];
    };
    std::vector<std::size_t> jumperOrder(jumpers.size());
    std::iota(jumperOrder.begin(), jumperOrder.end(), std::size_t{0});
    std::stable_sort(jumperOrder.begin(), jumperOrder.end(), [&](std::size_t first, std::size_t second) {
        return getSortPlace(first) < getSortPlace(second);
    });

    std::cout << "\n" << title << "\n" << std::string(50, '-') << "\n";
    for (std::size_t jumperIndex : jumperOrder)
    {
        const SkiJumper& jumper = jumpers[jumperIndex];
        const int place = places[jumperIndex];

        std::cout << std::right << std::setw(3) << (place == 0 ? std::string("-") : std::to_string(place)) << ". "
                  << std::left << std::setw(28) << getFullName(jumper) << std::setw(5) << jumper.country;
        if (place == 0)
        {
            std::cout << "banned for doping\n";
            continue;
        }
        std::cout << std::right << std::setw(10) << formatJumperPoints(jumper) << "\n";
    }
}

void showSampleSeason(const std::vector<SkiJumper>& jumpers, const std::vector<Hill>& hills, unsigned int seed)
{
    // Same seed as the Monte Carlo run, so this is exactly its first season.
    std::mt19937 randomEngine(seed);
    std::vector<SkiJumper> seasonJumpers = jumpers;
    CompetitionResults competitionResults;
    simulateSeason(seasonJumpers, hills, randomEngine, &competitionResults);

    std::cout << "Sample season (seed " << seed << ")\n";
    printCompetitionWinners(competitionResults, hills, seasonJumpers);

    printStandings("Overall World Cup standings", seasonJumpers, calculateOverallPlaces(seasonJumpers),
                   [](const SkiJumper& jumper) { return std::to_string(jumper.seasonPoints); });

    const bool hasFourHillsTournament =
        std::any_of(hills.begin(), hills.end(), [](const Hill& hill) { return hill.isFourHillsTournament; });
    if (hasFourHillsTournament)
    {
        printStandings("Four Hills Tournament standings", seasonJumpers, calculateFourHillsPlaces(seasonJumpers),
                       [](const SkiJumper& jumper) { return formatPoints(jumper.fourHillsTotalPoints); });
    }
    std::cout << "\n";
}
} // namespace

int main(int argumentCount, char* argumentValues[])
{
    try
    {
        const CommandLineOptions options = parseCommandLine(argumentCount, argumentValues);

        const std::vector<SkiJumper> jumpers = loadJumpersFromFile(options.jumpersFilePath);
        const std::vector<Hill> hills = loadHillsFromFile(options.hillsFilePath);

        // Without --seed every run is different; the printed seed lets you repeat it.
        const unsigned int seed = options.randomSeed ? *options.randomSeed : std::random_device{}();

        if (options.isVerbose)
        {
            showSampleSeason(jumpers, hills, seed);
        }

        std::cout << "Loaded " << jumpers.size() << " jumpers and " << hills.size() << " competitions\n";
        std::cout << "Simulating " << options.numberOfSeasons << " seasons (seed " << seed << ")...\n";

        const SeasonStatistics statistics = runMonteCarlo(jumpers, hills, options.numberOfSeasons, seed);

        printProbabilityTable(jumpers, statistics);
        writeResultsToCsv(options.outputFilePath, jumpers, statistics);
        std::cout << "\nResults saved to " << options.outputFilePath << "\n";
    }
    catch (const std::exception& error)
    {
        std::cerr << "Error: " << error.what() << "\n";
        printUsage(argumentValues[0]);
        return 1;
    }
    return 0;
}
