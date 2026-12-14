#pragma once

#include "Statistics.hpp"
#include "Types.hpp"

#include <string>
#include <vector>

void writeResultsToCsv(const std::string& filePath, const std::vector<SkiJumper>& jumpers,
                       const SeasonStatistics& statistics);
