#pragma once

#include <optional>
#include <string>

struct CommandLineOptions
{
    std::string jumpersFilePath = "data/jumpers.csv";
    std::string hillsFilePath = "data/hills.csv";
    std::string outputFilePath = "results.csv";
    int numberOfSeasons = 100000;
    std::optional<unsigned int> randomSeed;
    bool isVerbose = false;
    bool isShowcase = false;
};

CommandLineOptions parseCommandLine(int argumentCount, char* argumentValues[]);
void printUsage(const std::string& programName);
