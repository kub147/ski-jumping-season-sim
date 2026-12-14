#pragma once

#include "Types.hpp"

#include <string>
#include <vector>

std::vector<std::string> splitCsvLine(const std::string& line, char separator = ';');
std::vector<Hill> loadHillsFromFile(const std::string& filePath);
std::vector<SkiJumper> loadJumpersFromFile(const std::string& filePath);
