#include "JumpAnimation.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <iostream>
#include <sstream>
namespace
{
constexpr int canvasWidth = 80;
constexpr int canvasHeight = 48;

// Hill size is drawn at about 75% of the landing slope, so long jumps still fit on the screen.
constexpr double slopeLengthInHillSizes = 1.3;
constexpr double maxFlightHeightPixels = 6.0;
constexpr double pi = 3.14159265358979323846;

constexpr Color inrunTrackColor{214, 218, 228};
constexpr Color inrunRailColor{96, 100, 116};
constexpr Color takeoffEdgeColor{70, 74, 90};
constexpr Color constructionPointColor{220, 36, 36};
constexpr Color hillSizeColor{30, 110, 220};
Color blendColors(const Color& from, const Color& to, double amount)
{
    const double clampedAmount = std::clamp(amount, 0.0, 1.0);
    auto blendChannel = [clampedAmount](unsigned char fromChannel, unsigned char toChannel)
    { return static_cast<unsigned char>(std::lround(fromChannel + (toChannel - fromChannel) * clampedAmount)); };
    return Color{blendChannel(from.red, to.red), blendChannel(from.green, to.green), blendChannel(from.blue, to.blue)};
}

// Small deterministic hash, so the scenery and the crowd look the same in every frame.
unsigned pseudoRandom(unsigned value)
{
    value ^= value >> 16;
    value *= 0x7feb352dU;
    value ^= value >> 15;
    value *= 0x846ca68bU;
    value ^= value >> 16;
    return value;
}

void appendColorCode(std::string& output, const char* prefix, const Color& color)
{
    output += prefix;
    output += std::to_string(color.red) + ";" + std::to_string(color.green) + ";" + std::to_string(color.blue) + "m";
}

struct HillGeometry
{
    int inrunTopRow = 5;
    int takeoffColumn = 22;
    int takeoffRow = 19;
    int landingSlopeEndColumn = 66;
    int landingSlopeBottomRow = 43;

    int landingSlopeStartColumn() const { return takeoffColumn + 1; }
    int landingSlopeTopRow() const { return takeoffRow + 3; }
};

HillGeometry calculateHillGeometry(const Hill&)
{
    return HillGeometry{};
}

struct HillTheme
{
    Color skyTop{58, 112, 190};
    Color skyHorizon{178, 212, 240};
    Color mountain{132, 152, 190};
    Color mountainSnow{226, 234, 246};
    Color forest{34, 74, 58};
    Color snowSurface{252, 252, 255};
    Color deepSnow{176, 196, 224};
    // Banners along the outrun in the colors of the host country.
    std::array<Color, 3> bannerColors{Color{28, 62, 150}, Color{250, 250, 250}, Color{28, 62, 150}};
    double mountainBaseRow = 24.0; // smaller number means higher mountains
    double mountainAmplitude = 5.0;
};

HillTheme selectHillTheme(const Hill&)
{
    return HillTheme{};
}
void drawSky(PixelCanvas& canvas, const HillTheme& theme)
{
    for (int row = 0; row < canvasHeight; ++row)
    {
        const Color rowColor = blendColors(theme.skyTop, theme.skyHorizon, static_cast<double>(row) / (canvasHeight * 0.7));
        for (int column = 0; column < canvasWidth; ++column)
        {
            canvas[row][column] = rowColor;
        }
    }
}

double calculateMountainRidgeRow(int column, const HillTheme& theme)
{
    const double position = static_cast<double>(column);
    return theme.mountainBaseRow + theme.mountainAmplitude * std::sin(position * 0.11) +
           0.6 * theme.mountainAmplitude * std::sin(position * 0.29 + 1.3);
}

void drawMountains(PixelCanvas& canvas, const HillTheme& theme)
{
    for (int column = 0; column < canvasWidth; ++column)
    {
        const double ridgeRow = calculateMountainRidgeRow(column, theme);
        const int firstRow = static_cast<int>(ridgeRow);
        // High peaks get a snow cap.
        const int snowCapRows = ridgeRow < theme.mountainBaseRow ? 2 : 0;
        for (int row = firstRow; row < canvasHeight; ++row)
        {
            setPixel(canvas, column, row, row < firstRow + snowCapRows ? theme.mountainSnow : theme.mountain);
        }
    }
}

int calculateTreeHeight(int column)
{
    // Pine trees: a narrow triangle every four pixels.
    const int treeOffset = column % 4;
    if (treeOffset == 0 || treeOffset == 3)
    {
        return 1;
    }
    return 3 + static_cast<int>(pseudoRandom(static_cast<unsigned>(column / 4)) % 3) - (treeOffset == 2 ? 1 : 0);
}

void drawForest(PixelCanvas& canvas, const HillTheme& theme)
{
    for (int column = 0; column < canvasWidth; ++column)
    {
        const int forestRow = 33 + static_cast<int>(std::lround(1.5 * std::sin(column * 0.45)));
        for (int row = forestRow - calculateTreeHeight(column); row < canvasHeight; ++row)
        {
            setPixel(canvas, column, row, theme.forest);
        }
    }
}

void drawFenceAndCrowd(PixelCanvas& canvas, const Hill& hill, const HillTheme& theme)
{
    for (int column = calculateHillGeometry(hill).landingSlopeEndColumn + 3; column < canvasWidth; ++column)
    {
        const int fenceRow = calculateSlopeRow(column, hill) - 4;
        const std::size_t stripe = static_cast<std::size_t>(column / 3);
        setPixel(canvas, column, fenceRow, theme.bannerColors[stripe % theme.bannerColors.size()]);
        setPixel(canvas, column, fenceRow + 1, theme.bannerColors[(stripe + 1) % theme.bannerColors.size()]);

        // Spectators behind the fence: a head and a colorful jacket.
        if (column % 2 == 0)
        {
            const unsigned randomValue = pseudoRandom(static_cast<unsigned>(column) * 7919U);
            const Color jacketColor{static_cast<unsigned char>(80 + randomValue % 170),
                                    static_cast<unsigned char>(40 + (randomValue >> 8) % 170),
                                    static_cast<unsigned char>(40 + (randomValue >> 16) % 200)};
            setPixel(canvas, column, fenceRow - 1, jacketColor);
            setPixel(canvas, column, fenceRow - 2, Color{240, 200, 170});
        }
    }
}

void drawDistanceMarker(PixelCanvas& canvas, const Hill& hill, int column, Color markerColor)
{
    const int surfaceRow = calculateSlopeRow(column, hill);
    for (int row = surfaceRow; row <= surfaceRow + 3; ++row)
    {
        setPixel(canvas, column, row, markerColor);
    }
}
} // namespace

void clearScreen()
{
    std::cout << "\033[2J\033[H";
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

void printFrame(const PixelCanvas& canvas, const std::string& caption)
{
    // Drawing over the previous frame instead of clearing the screen avoids flickering.
    std::string frame = "\033[H";
    std::istringstream captionLines(caption);
    std::string captionLine;
    for (int lineNumber = 0; lineNumber < 2; ++lineNumber)
    {
        if (!std::getline(captionLines, captionLine))
        {
            captionLine.clear();
        }
        frame += "\033[1m" + captionLine + "\033[0m\033[K\n";
    }
    frame += renderCanvas(canvas);
    std::cout << frame << std::flush;
}

double calculateSlopeHeight(double column, const Hill& hill)
{
    const HillGeometry geometry = calculateHillGeometry(hill);
    if (column <= geometry.takeoffColumn)
    {
        // The inrun is steep at the top and flattens out on the takeoff table.
        const double inrunProgress = std::max(column, 0.0) / geometry.takeoffColumn;
        return geometry.inrunTopRow + (geometry.takeoffRow - geometry.inrunTopRow) * std::sin(inrunProgress * pi / 2.0);
    }

    // Gentle knoll after the takeoff, steep landing area in the middle, flat outrun at the end.
    const double slopeProgress = (column - geometry.landingSlopeStartColumn()) /
                                 (geometry.landingSlopeEndColumn - geometry.landingSlopeStartColumn());
    const double slopeDrop = 0.5 - 0.5 * std::cos(std::clamp(slopeProgress, 0.0, 1.0) * pi);
    return geometry.landingSlopeTopRow() + slopeDrop * (geometry.landingSlopeBottomRow - geometry.landingSlopeTopRow());
}

int calculateSlopeRow(int column, const Hill& hill)
{
    return static_cast<int>(std::lround(calculateSlopeHeight(column, hill)));
}

int calculateLandingColumn(double distanceMeters, const Hill& hill)
{
    const double slopeLengthMeters = hill.hillSize * slopeLengthInHillSizes;
    const double landingProgress = slopeLengthMeters > 0.0 ? distanceMeters / slopeLengthMeters : 0.0;
    const HillGeometry geometry = calculateHillGeometry(hill);
    const int landingColumn =
        geometry.landingSlopeStartColumn() +
        static_cast<int>(std::lround(landingProgress * (geometry.landingSlopeEndColumn - geometry.landingSlopeStartColumn())));
    return std::clamp(landingColumn, geometry.landingSlopeStartColumn(), canvasWidth - 8);
}

PixelCanvas drawHillProfile(const Hill& hill)
{
    const HillTheme theme = selectHillTheme(hill);
    const HillGeometry geometry = calculateHillGeometry(hill);
    PixelCanvas canvas = createCanvas(canvasWidth, canvasHeight, theme.skyTop);
    drawSky(canvas, theme);
    drawMountains(canvas, theme);
    drawForest(canvas, theme);

    for (int column = 0; column < canvasWidth; ++column)
    {
        const int surfaceRow = calculateSlopeRow(column, hill);
        for (int row = surfaceRow; row < canvasHeight; ++row)
        {
            // Snow gets slightly blue deeper below the surface, which gives the hill some volume.
            const double depth = static_cast<double>(row - surfaceRow) / 14.0;
            canvas[row][column] = blendColors(theme.snowSurface, theme.deepSnow, depth);
        }

        if (column <= geometry.takeoffColumn)
        {
            setPixel(canvas, column, surfaceRow, inrunTrackColor);
            setPixel(canvas, column, surfaceRow + 1, inrunRailColor);
        }
    }

    // Edge of the takeoff table.
    for (int row = geometry.takeoffRow; row < geometry.landingSlopeTopRow(); ++row)
    {
        setPixel(canvas, geometry.takeoffColumn, row, takeoffEdgeColor);
    }

    drawFenceAndCrowd(canvas, hill, theme);
    drawDistanceMarker(canvas, hill, calculateLandingColumn(hill.constructionPoint, hill), constructionPointColor);
    drawDistanceMarker(canvas, hill, calculateLandingColumn(hill.hillSize, hill), hillSizeColor);
    return canvas;
}

std::vector<CanvasPosition> calculateFlightPath(double distanceMeters, const Hill& hill)
{
    const HillGeometry geometry = calculateHillGeometry(hill);
    const int landingColumn = calculateLandingColumn(distanceMeters, hill);
    const int flightLengthColumns = landingColumn - geometry.takeoffColumn;

    std::vector<CanvasPosition> flightPath;
    for (int column = geometry.takeoffColumn + 1; column <= landingColumn; ++column)
    {
        // A ski jumper flies just a few meters above the slope: highest in the middle of the jump,
        // touching the snow again at the landing point. Right after the takeoff he is still at table height.
        const double flightProgress = static_cast<double>(column - geometry.takeoffColumn) / flightLengthColumns;
        const double heightAboveSlope = maxFlightHeightPixels * std::sin(flightProgress * pi) +
                                        (geometry.landingSlopeTopRow() - geometry.takeoffRow) * std::pow(1.0 - flightProgress, 3.0);

        int row = static_cast<int>(std::lround(calculateSlopeHeight(column, hill) - 1.0 - heightAboveSlope));
        row = std::clamp(row, 0, calculateSlopeRow(column, hill) - 1);
        flightPath.push_back({column, row});
    }
    return flightPath;
}
