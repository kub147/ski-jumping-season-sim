#pragma once

#include "Types.hpp"

#include <string>
#include <vector>

using AsciiCanvas = std::vector<std::string>;

struct Color
{
    unsigned char red = 0;
    unsigned char green = 0;
    unsigned char blue = 0;

    bool operator==(const Color& other) const = default;
};

// Every terminal cell shows two pixels: the upper one as the text color of a half block
// character, the lower one as the background color.
using PixelCanvas = std::vector<std::vector<Color>>;

struct CanvasPosition
{
    int column = 0;
    int row = 0;
};

void clearScreen();
void printFrame(const AsciiCanvas& canvas, const std::string& caption);

PixelCanvas createCanvas(int width, int height, Color color);
void setPixel(PixelCanvas& canvas, int column, int row, Color color);
std::string renderCanvas(const PixelCanvas& canvas);

int calculateSlopeRow(int column);
int calculateLandingColumn(double distanceMeters, const Hill& hill);
AsciiCanvas drawHillProfile(const Hill& hill);

std::vector<CanvasPosition> calculateFlightPath(double distanceMeters, const Hill& hill);
