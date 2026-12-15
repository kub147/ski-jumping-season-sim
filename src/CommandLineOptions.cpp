#include "CommandLineOptions.hpp"

#include <iostream>
#include <stdexcept>

namespace
{
std::string requireNextArgument(int& argumentIndex, int argumentCount, char* argumentValues[])
{
    const std::string optionName = argumentValues[argumentIndex];
    if (argumentIndex + 1 >= argumentCount)
    {
        throw std::invalid_argument("Missing value for option " + optionName);
    }
    ++argumentIndex;
    return argumentValues[argumentIndex];
}
} // namespace

CommandLineOptions parseCommandLine(int argumentCount, char* argumentValues[])
{
    CommandLineOptions options;

    for (int argumentIndex = 1; argumentIndex < argumentCount; ++argumentIndex)
    {
        const std::string argument = argumentValues[argumentIndex];

        if (argument == "--jumpers")
        {
            options.jumpersFilePath = requireNextArgument(argumentIndex, argumentCount, argumentValues);
        }
        else if (argument == "--hills")
        {
            options.hillsFilePath = requireNextArgument(argumentIndex, argumentCount, argumentValues);
        }
        else if (argument == "--output")
        {
            options.outputFilePath = requireNextArgument(argumentIndex, argumentCount, argumentValues);
        }
        else if (argument == "--seasons")
        {
            options.numberOfSeasons = std::stoi(requireNextArgument(argumentIndex, argumentCount, argumentValues));
            if (options.numberOfSeasons <= 0)
            {
                throw std::invalid_argument("--seasons must be a positive number");
            }
        }
        else if (argument == "--seed")
        {
            options.randomSeed = static_cast<unsigned int>(
                std::stoul(requireNextArgument(argumentIndex, argumentCount, argumentValues)));
        }
        else if (argument == "--verbose")
        {
            options.isVerbose = true;
        }
        else if (argument == "--showcase")
        {
            options.isShowcase = true;
        }
        else
        {
            throw std::invalid_argument("Unknown option: " + argument);
        }
    }
    return options;
}

void printUsage(const std::string& programName)
{
    std::cout << "Usage: " << programName
              << " [--jumpers FILE] [--hills FILE] [--seasons N] [--seed N] [--output FILE] [--verbose] [--showcase]\n";
}
