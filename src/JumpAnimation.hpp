#pragma once

#include "Types.hpp"

#include <string>
#include <vector>

using AsciiCanvas = std::vector<std::string>;

struct CanvasPosition
{
    int column = 0;
    int row = 0;
};

void clearScreen();
void printFrame(const AsciiCanvas& canvas, const std::string& caption);

int calculateSlopeRow(int column);
int calculateLandingColumn(double distanceMeters, const Hill& hill);
AsciiCanvas drawHillProfile(const Hill& hill);

std::vector<CanvasPosition> calculateFlightPath(double distanceMeters, const Hill& hill);
