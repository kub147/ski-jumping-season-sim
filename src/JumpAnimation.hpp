#pragma once

#include "Types.hpp"

#include <string>
#include <vector>

using AsciiCanvas = std::vector<std::string>;

void clearScreen();
void printFrame(const AsciiCanvas& canvas, const std::string& caption);

int calculateSlopeRow(int column);
int calculateLandingColumn(double distanceMeters, const Hill& hill);
AsciiCanvas drawHillProfile(const Hill& hill);
