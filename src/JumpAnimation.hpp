#pragma once

#include "Types.hpp"

#include <string>
#include <vector>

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

enum class JumperPose
{
    Inrun,
    Flight,
    Landed,
    Tumbling,
    Lying
};

void enableTerminalColors();

void clearScreen();
PixelCanvas createCanvas(int width, int height, Color color);
void setPixel(PixelCanvas& canvas, int column, int row, Color color);
std::string renderCanvas(const PixelCanvas& canvas);
void printFrame(const PixelCanvas& canvas, const std::string& caption);

double calculateSlopeHeight(double column, const Hill& hill);
int calculateSlopeRow(int column, const Hill& hill);
int calculateLandingColumn(double distanceMeters, const Hill& hill);
PixelCanvas drawHillProfile(const Hill& hill);

std::vector<CanvasPosition> calculateFlightPath(double distanceMeters, const Hill& hill);

void drawWindStreaks(PixelCanvas& canvas, const Wind& wind, const Hill& hill, int frameNumber);
void drawJumper(PixelCanvas& canvas, const CanvasPosition& skiPosition, JumperPose pose, int frameNumber = 0);
void drawSnowSpray(PixelCanvas& canvas, const CanvasPosition& position, int frameNumber);

std::string describeWind(const Wind& wind);
std::string describeJumpResult(const JumpResult& result);
void playJumpAnimation(const JumpResult& result, const Hill& hill);
