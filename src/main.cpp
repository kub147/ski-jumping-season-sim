#include "CommandLineOptions.hpp"
#include "Competition.hpp"
#include "DataLoader.hpp"
#include "JumpAnimation.hpp"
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
#include <thread>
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

struct SeasonJump
{
    const JumpResult* jump = nullptr;
    const Hill* hill = nullptr;
    int round = 0;
    int jumperIndex = 0;
};

// The highest scoring jump of one jumper in the season. Falls and suit disqualifications are skipped.
SeasonJump findBestJump(const CompetitionResults& competitionResults, const std::vector<Hill>& hills,
                        int jumperIndex)
{
    SeasonJump bestJump;
    for (std::size_t competitionIndex = 0; competitionIndex < competitionResults.size(); ++competitionIndex)
    {
        for (const CompetitionEntry& entry : competitionResults[competitionIndex])
        {
            if (entry.jumperIndex != jumperIndex)
            {
                continue;
            }
            for (int round = 1; round <= 2; ++round)
            {
                const JumpResult& jump = round == 1 ? entry.firstJump : entry.secondJump;
                if (jump.hasFallen || jump.isDisqualified)
                {
                    continue;
                }
                if (bestJump.jump == nullptr || jump.totalPoints > bestJump.jump->totalPoints)
                {
                    bestJump = {&jump, &hills[competitionIndex], round, jumperIndex};
                }
            }
        }
    }
    return bestJump;
}

void animateSeasonWinnerJump(const CompetitionResults& competitionResults, const std::vector<Hill>& hills,
                             const std::vector<SkiJumper>& seasonJumpers)
{
    const std::vector<int> overallPlaces = calculateOverallPlaces(seasonJumpers);
    const auto winnerPlace = std::find(overallPlaces.begin(), overallPlaces.end(), 1);
    if (winnerPlace == overallPlaces.end())
    {
        return;
    }
    const int winnerIndex = static_cast<int>(winnerPlace - overallPlaces.begin());
    const SeasonJump bestJump = findBestJump(competitionResults, hills, winnerIndex);
    if (bestJump.jump == nullptr)
    {
        return;
    }

    // The animation takes a few seconds, so it runs once here and never inside the Monte Carlo loop.
    playJumpAnimation(*bestJump.jump, *bestJump.hill);

    // The animation does not know the jumper, so the name is printed here.
    const SkiJumper& winner = seasonJumpers[winnerIndex];
    std::cout << "\n\nBest jump of the season winner " << getFullName(winner) << " (" << winner.country << "): "
              << bestJump.hill->city << ", round " << bestJump.round << ", "
              << formatPoints(bestJump.jump->distanceMeters) << " m, " << formatPoints(bestJump.jump->totalPoints)
              << " pts\n\n";
}

// Best and worst jump of one competition. Suit disqualifications are skipped, falls count as bad jumps.
std::pair<SeasonJump, SeasonJump> findBestAndWorstJump(const std::vector<CompetitionEntry>& entries,
                                                       const Hill& hill)
{
    SeasonJump bestJump;
    SeasonJump worstJump;
    for (const CompetitionEntry& entry : entries)
    {
        for (int round = 1; round <= 2; ++round)
        {
            const JumpResult& jump = round == 1 ? entry.firstJump : entry.secondJump;
            if (jump.isDisqualified)
            {
                continue;
            }
            if (bestJump.jump == nullptr || jump.totalPoints > bestJump.jump->totalPoints)
            {
                bestJump = {&jump, &hill, round, entry.jumperIndex};
            }
            if (worstJump.jump == nullptr || jump.totalPoints < worstJump.jump->totalPoints)
            {
                worstJump = {&jump, &hill, round, entry.jumperIndex};
            }
        }
    }
    return {bestJump, worstJump};
}

void playShowcaseJump(const SeasonJump& seasonJump, const std::vector<SkiJumper>& jumpers, const std::string& label,
                      int competitionNumber, int numberOfCompetitions)
{
    constexpr auto pauseAfterJump = std::chrono::milliseconds(2000);

    if (seasonJump.jump == nullptr)
    {
        return;
    }
    playJumpAnimation(*seasonJump.jump, *seasonJump.hill);

    const SkiJumper& jumper = jumpers[seasonJump.jumperIndex];
    std::cout << "\n\n[" << competitionNumber << "/" << numberOfCompetitions << "] " << label << " in "
              << seasonJump.hill->city << ": " << getFullName(jumper) << " (" << jumper.country << "), round "
              << seasonJump.round << "\n"
              << std::flush;
    std::this_thread::sleep_for(pauseAfterJump);
}

// Goes once through the whole calendar of one season and animates the best and the worst jump on every hill.
void playSeasonShowcase(const std::vector<SkiJumper>& jumpers, const std::vector<Hill>& hills, unsigned int seed)
{
    std::mt19937 randomEngine(seed);
    std::vector<SkiJumper> seasonJumpers = jumpers;
    CompetitionResults competitionResults;
    simulateSeason(seasonJumpers, hills, randomEngine, &competitionResults);

    const int numberOfCompetitions = static_cast<int>(competitionResults.size());
    for (int competitionIndex = 0; competitionIndex < numberOfCompetitions; ++competitionIndex)
    {
        const auto [bestJump, worstJump] =
            findBestAndWorstJump(competitionResults[competitionIndex], hills[competitionIndex]);
        playShowcaseJump(bestJump, seasonJumpers, "Best jump", competitionIndex + 1, numberOfCompetitions);
        playShowcaseJump(worstJump, seasonJumpers, "Worst jump", competitionIndex + 1, numberOfCompetitions);
    }
    std::cout << "\nShowcase finished (seed " << seed << ")\n";
}

void showSampleSeason(const std::vector<SkiJumper>& jumpers, const std::vector<Hill>& hills, unsigned int seed)
{
    // Same seed as the Monte Carlo run, so this is exactly its first season.
    std::mt19937 randomEngine(seed);
    std::vector<SkiJumper> seasonJumpers = jumpers;
    CompetitionResults competitionResults;
    simulateSeason(seasonJumpers, hills, randomEngine, &competitionResults);

    // The animation clears the screen, so it has to come before the standings or they would disappear.
    animateSeasonWinnerJump(competitionResults, hills, seasonJumpers);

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

        if (options.isShowcase)
        {
            playSeasonShowcase(jumpers, hills, seed);
            return 0;
        }

        if (options.isVerbose)
        {
            // Goes first: the jump animation clears the screen and would wipe anything printed before it.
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
