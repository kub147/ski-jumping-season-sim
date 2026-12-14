#include "JumpAnimation.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>

namespace
{
constexpr int canvasWidth = 78;
constexpr int canvasHeight = 20;
constexpr int inrunTopRow = 1;
constexpr int takeoffColumn = 16;
constexpr int takeoffRow = 7;
constexpr int landingSlopeStartColumn = takeoffColumn + 1;
constexpr int landingSlopeTopRow = takeoffRow + 2;
constexpr int landingSlopeBottomRow = canvasHeight - 2;
// Hill size is drawn at about 80% of the slope, so long jumps still fit on the screen.
constexpr double slopeLengthInHillSizes = 1.25;
constexpr double pi = 3.14159265358979323846;
constexpr double flightArcHeightRows = 1.5;

void appendColorCode(std::string& output, const char* prefix, const Color& color)
{
    output += prefix;
    output += std::to_string(color.red) + ";" + std::to_string(color.green) + ";" + std::to_string(color.blue) + "m";
}
} // namespace

void clearScreen()
{
    std::cout << "\033[2J\033[H";
}

void printFrame(const AsciiCanvas& canvas, const std::string& caption)
{
    clearScreen();
    std::cout << caption << "\n";
    for (const std::string& canvasLine : canvas)
    {
        std::cout << canvasLine << "\n";
    }
    std::cout << std::flush;
}

PixelCanvas createCanvas(int width, int height, Color color)
{
    return PixelCanvas(height, std::vector<Color>(width, color));
}

void setPixel(PixelCanvas& canvas, int column, int row, Color color)
{
    const bool isInsideCanvas = row >= 0 && row < static_cast<int>(canvas.size()) && column >= 0 &&
                                column < static_cast<int>(canvas[row].size());
    if (isInsideCanvas)
    {
        canvas[row][column] = color;
    }
}

std::string renderCanvas(const PixelCanvas& canvas)
{
    const std::string upperHalfBlock = "\xE2\x96\x80"; // U+2580 in UTF-8
    std::string output;

    for (std::size_t row = 0; row + 1 < canvas.size(); row += 2)
    {
        const Color* currentTextColor = nullptr;
        const Color* currentBackgroundColor = nullptr;
        for (std::size_t column = 0; column < canvas[row].size(); ++column)
        {
            const Color& upperPixel = canvas[row][column];
            const Color& lowerPixel = canvas[row + 1][column];

            // Only send a color code when the color changes, it keeps every frame small.
            if (currentBackgroundColor == nullptr || !(*currentBackgroundColor == lowerPixel))
            {
                appendColorCode(output, "\033[48;2;", lowerPixel);
                currentBackgroundColor = &lowerPixel;
            }
            if (upperPixel == lowerPixel)
            {
                output += ' ';
                continue;
            }
            if (currentTextColor == nullptr || !(*currentTextColor == upperPixel))
            {
                appendColorCode(output, "\033[38;2;", upperPixel);
                currentTextColor = &upperPixel;
            }
            output += upperHalfBlock;
        }
        output += "\033[0m\n";
    }
    return output;
}

int calculateSlopeRow(int column)
{
    if (column <= takeoffColumn)
    {
        const double inrunProgress = static_cast<double>(column) / takeoffColumn;
        return inrunTopRow + static_cast<int>(std::lround(inrunProgress * (takeoffRow - inrunTopRow)));
    }

    // The landing slope is steep right after the knoll and flattens out towards the outrun.
    const double slopeProgress =
        static_cast<double>(column - landingSlopeStartColumn) / (canvasWidth - 1 - landingSlopeStartColumn);
    const double slopeDrop = std::sin(std::clamp(slopeProgress, 0.0, 1.0) * pi / 2.0);
    return landingSlopeTopRow + static_cast<int>(std::lround(slopeDrop * (landingSlopeBottomRow - landingSlopeTopRow)));
}

int calculateLandingColumn(double distanceMeters, const Hill& hill)
{
    const double slopeLengthMeters = hill.hillSize * slopeLengthInHillSizes;
    const double landingProgress = slopeLengthMeters > 0.0 ? distanceMeters / slopeLengthMeters : 0.0;
    const int landingColumn =
        landingSlopeStartColumn +
        static_cast<int>(std::lround(landingProgress * (canvasWidth - 1 - landingSlopeStartColumn)));
    return std::clamp(landingColumn, landingSlopeStartColumn, canvasWidth - 1);
}

AsciiCanvas drawHillProfile(const Hill& hill)
{
    AsciiCanvas canvas(canvasHeight, std::string(canvasWidth, ' '));

    for (int column = 0; column < canvasWidth; ++column)
    {
        const int slopeRow = calculateSlopeRow(column);
        const bool isGoingDown = column + 1 < canvasWidth && calculateSlopeRow(column + 1) > slopeRow &&
                                 column != takeoffColumn;
        canvas[slopeRow][column] = isGoingDown ? '\\' : '_';
    }

    const int constructionPointColumn = calculateLandingColumn(hill.constructionPoint, hill);
    const int hillSizeColumn = calculateLandingColumn(hill.hillSize, hill);
    canvas[calculateSlopeRow(constructionPointColumn) + 1][constructionPointColumn] = 'K';
    canvas[calculateSlopeRow(hillSizeColumn) + 1][hillSizeColumn] = 'H';

    return canvas;
}

std::vector<CanvasPosition> calculateFlightPath(double distanceMeters, const Hill& hill)
{
    const int landingColumn = calculateLandingColumn(distanceMeters, hill);
    const int landingRow = calculateSlopeRow(landingColumn) - 1;
    const int flightLengthColumns = landingColumn - takeoffColumn;

    std::vector<CanvasPosition> flightPath;
    for (int column = takeoffColumn + 1; column <= landingColumn; ++column)
    {
        const double flightProgress = static_cast<double>(column - takeoffColumn) / flightLengthColumns;
        const double straightLineRow = takeoffRow - 1 + (landingRow - takeoffRow + 1) * flightProgress;
        const double arcLift = flightArcHeightRows * std::sin(flightProgress * pi);

        int row = static_cast<int>(std::lround(straightLineRow - arcLift));
        row = std::clamp(row, 0, calculateSlopeRow(column) - 1);
        flightPath.push_back({column, row});
    }
    return flightPath;
}
