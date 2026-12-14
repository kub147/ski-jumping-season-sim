#include "DataLoader.hpp"

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace
{
constexpr std::size_t hillColumnCount = 5;
constexpr std::size_t jumperColumnCount = 10;

std::ifstream openInputFile(const std::string& filePath)
{
    std::ifstream inputFile(filePath);
    if (!inputFile)
    {
        throw std::runtime_error("Cannot open file: " + filePath);
    }
    return inputFile;
}

void checkColumnCount(const std::vector<std::string>& fields, std::size_t expectedColumnCount,
                      const std::string& filePath, int lineNumber)
{
    if (fields.size() != expectedColumnCount)
    {
        throw std::runtime_error(filePath + ":" + std::to_string(lineNumber) + ": expected " +
                                 std::to_string(expectedColumnCount) + " columns, got " +
                                 std::to_string(fields.size()));
    }
}
} // namespace

std::vector<std::string> splitCsvLine(const std::string& line, char separator)
{
    std::vector<std::string> fields;
    std::stringstream lineStream(line);
    std::string field;
    while (std::getline(lineStream, field, separator))
    {
        if (!field.empty() && field.back() == '\r')
        {
            field.pop_back();
        }
        fields.push_back(field);
    }
    return fields;
}

std::vector<Hill> loadHillsFromFile(const std::string& filePath)
{
    std::ifstream inputFile = openInputFile(filePath);
    std::vector<Hill> hills;
    std::string line;
    std::getline(inputFile, line); // skip header
    int lineNumber = 1;

    while (std::getline(inputFile, line))
    {
        ++lineNumber;
        if (line.empty())
        {
            continue;
        }
        const std::vector<std::string> fields = splitCsvLine(line);
        checkColumnCount(fields, hillColumnCount, filePath, lineNumber);

        Hill hill;
        hill.city = fields[0];
        hill.country = fields[1];
        hill.hillSize = std::stod(fields[2]);
        hill.constructionPoint = std::stod(fields[3]);
        hill.isFourHillsTournament = fields[4] == "1";
        hills.push_back(hill);
    }
    return hills;
}

std::vector<SkiJumper> loadJumpersFromFile(const std::string& filePath)
{
    std::ifstream inputFile = openInputFile(filePath);
    std::vector<SkiJumper> jumpers;
    std::string line;
    std::getline(inputFile, line); // skip header
    int lineNumber = 1;

    while (std::getline(inputFile, line))
    {
        ++lineNumber;
        if (line.empty())
        {
            continue;
        }
        const std::vector<std::string> fields = splitCsvLine(line);
        checkColumnCount(fields, jumperColumnCount, filePath, lineNumber);

        SkiJumper jumper;
        jumper.firstName = fields[0];
        jumper.lastName = fields[1];
        jumper.country = fields[2];
        jumper.strength = std::stod(fields[3]);
        jumper.styleSkill = std::stod(fields[4]);
        jumper.windSkill = std::stod(fields[5]);
        jumper.weightKg = std::stod(fields[6]);
        jumper.heightCm = std::stod(fields[7]);
        jumper.suitRiskLevel = std::stod(fields[8]);
        jumper.usesDoping = fields[9] == "1";
        jumpers.push_back(jumper);
    }
    return jumpers;
}
