#include "CommandLineOptions.hpp"
#include "DataLoader.hpp"
#include "MonteCarlo.hpp"
#include "ResultsPrinter.hpp"
#include "ResultsWriter.hpp"

#include <exception>
#include <iostream>
#include <random>

int main(int argumentCount, char* argumentValues[])
{
    try
    {
        const CommandLineOptions options = parseCommandLine(argumentCount, argumentValues);

        const std::vector<SkiJumper> jumpers = loadJumpersFromFile(options.jumpersFilePath);
        const std::vector<Hill> hills = loadHillsFromFile(options.hillsFilePath);

        // Without --seed every run is different; the printed seed lets you repeat it.
        const unsigned int seed = options.randomSeed ? *options.randomSeed : std::random_device{}();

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
