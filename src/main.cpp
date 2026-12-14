#include "CommandLineOptions.hpp"
#include "DataLoader.hpp"

#include <exception>
#include <iostream>

int main(int argumentCount, char* argumentValues[])
{
    try
    {
        const CommandLineOptions options = parseCommandLine(argumentCount, argumentValues);

        const std::vector<SkiJumper> jumpers = loadJumpersFromFile(options.jumpersFilePath);
        const std::vector<Hill> hills = loadHillsFromFile(options.hillsFilePath);

        std::cout << "Loaded " << jumpers.size() << " jumpers and " << hills.size() << " competitions\n";
        std::cout << "Simulating " << options.numberOfSeasons << " seasons...\n";

        // TODO: runMonteCarlo(...) and printing results, once the season simulation is merged
    }
    catch (const std::exception& error)
    {
        std::cerr << "Error: " << error.what() << "\n";
        printUsage(argumentValues[0]);
        return 1;
    }
    return 0;
}
