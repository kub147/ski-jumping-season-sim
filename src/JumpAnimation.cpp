#include "JumpAnimation.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <thread>

#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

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
constexpr Color flightTrailColor{255, 110, 20};
constexpr Color windStreakColor{236, 244, 252};
constexpr Color snowSprayColor{255, 255, 255};

constexpr auto introFrameDuration = std::chrono::milliseconds(700);
constexpr auto inrunFrameDuration = std::chrono::milliseconds(45);
constexpr auto flightFrameDuration = std::chrono::milliseconds(50);
constexpr auto landingFrameDuration = std::chrono::milliseconds(60);
constexpr auto tumblingFrameDuration = std::chrono::milliseconds(110);
constexpr auto lastFrameDuration = std::chrono::milliseconds(1500);
constexpr int outrunSlidePixels = 12;
constexpr int tumblingFrames = 8;

// Sprites are drawn with the skis (last row) standing on the given position.
// '.' is transparent, the other letters are looked up in colorForSpriteLetter.
using Sprite = std::vector<std::string>;

const Sprite inrunSprite{
    "...HH.",
    "..BBHH",
    ".BBBB.",
    ".D..D.",
    "SSSSSS",
};
const Sprite flightSprite{
    "........HH",
    "......BBHH",
    "....BBBB..",
    "..DDBB....",
    "SSSSSSSSSS",
};
const Sprite landedSprite{
    "..HH.",
    "..HH.",
    ".BBB.",
    ".BBB.",
    ".D.D.",
    "SSSSSS",
};
const std::array<Sprite, 2> tumblingSprites{
    Sprite{
        "S..HH",
        ".SBBH",
        "..BBS",
        ".DD.S",
    },
    Sprite{
        "HH..S",
        "HBBS.",
        "SBB..",
        "S.DD.",
    },
};
const Sprite lyingSprite{
    "HHBBBDD.",
    "SSSSSSSS",
};

Color colorForSpriteLetter(char letter)
{
    switch (letter)
    {
    case 'H':
        return Color{230, 36, 40}; // helmet
    case 'B':
        return Color{250, 204, 40}; // suit
    case 'D':
        return Color{190, 130, 20}; // legs
    default:
        return Color{24, 24, 34}; // skis
    }
}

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

void drawSprite(PixelCanvas& canvas, const Sprite& sprite, const CanvasPosition& skiPosition, int anchorColumn)
{
    const int spriteHeight = static_cast<int>(sprite.size());
    for (int spriteRow = 0; spriteRow < spriteHeight; ++spriteRow)
    {
        for (int spriteColumn = 0; spriteColumn < static_cast<int>(sprite[spriteRow].size()); ++spriteColumn)
        {
            const char letter = sprite[spriteRow][spriteColumn];
            if (letter != '.')
            {
                setPixel(canvas, skiPosition.column - anchorColumn + spriteColumn,
                         skiPosition.row - (spriteHeight - 1) + spriteRow, colorForSpriteLetter(letter));
            }
        }
    }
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

// Ski flying hills (K 170 and more) are drawn higher and longer, small hills lower and shorter.
HillGeometry calculateHillGeometry(const Hill& hill)
{
    if (hill.constructionPoint >= 170.0)
    {
        return HillGeometry{2, 20, 15, 70, 45};
    }
    if (hill.constructionPoint < 100.0)
    {
        return HillGeometry{9, 22, 22, 58, 40};
    }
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
    bool isNight = false;
    bool hasNorthernLights = false;
};

constexpr Color flagWhite{250, 250, 250};
constexpr Color flagRed{215, 30, 40};
constexpr Color flagBlue{24, 64, 170};

HillTheme selectHillTheme(const Hill& hill)
{
    HillTheme theme;
    if (hill.country == "POL")
    {
        theme.bannerColors = {flagWhite, flagRed, flagRed};
        if (hill.city == "Zakopane")
        {
            theme.mountainBaseRow = 20.0; // the Tatras
            theme.mountainAmplitude = 6.0;
        }
    }
    else if (hill.country == "GER")
    {
        theme.bannerColors = {Color{20, 20, 20}, flagRed, Color{250, 200, 20}};
        theme.mountainBaseRow = 26.0;
        theme.mountainAmplitude = 3.0;
    }
    else if (hill.country == "AUT" || hill.country == "SUI")
    {
        theme.bannerColors = {flagRed, flagWhite, flagRed};
        theme.skyTop = Color{36, 104, 200};
        theme.mountainBaseRow = 18.0; // the Alps
        theme.mountainAmplitude = 7.0;
    }
    else if (hill.country == "SLO")
    {
        theme.bannerColors = {flagWhite, flagBlue, flagRed};
        theme.skyTop = Color{40, 120, 220};
        theme.skyHorizon = Color{190, 225, 250};
        theme.forest = Color{40, 96, 52};
        theme.mountainBaseRow = 16.0; // the Julian Alps around Planica
        theme.mountainAmplitude = 8.0;
    }
    else if (hill.country == "NOR")
    {
        // Short winter day: the competition ends at dusk.
        theme.bannerColors = {flagRed, flagWhite, flagBlue};
        theme.skyTop = Color{36, 44, 104};
        theme.skyHorizon = Color{246, 150, 108};
        theme.mountain = Color{92, 90, 130};
        theme.mountainSnow = Color{230, 200, 210};
        theme.forest = Color{24, 50, 44};
        theme.snowSurface = Color{250, 236, 236};
        theme.deepSnow = Color{170, 160, 200};
        theme.mountainBaseRow = 27.0;
        theme.mountainAmplitude = 3.0;
    }
    else if (hill.country == "FIN")
    {
        // Polar night with northern lights.
        theme.bannerColors = {flagWhite, flagBlue, flagWhite};
        theme.skyTop = Color{6, 10, 30};
        theme.skyHorizon = Color{20, 40, 80};
        theme.mountain = Color{30, 40, 70};
        theme.mountainSnow = Color{120, 140, 180};
        theme.forest = Color{10, 30, 28};
        theme.snowSurface = Color{200, 214, 240};
        theme.deepSnow = Color{100, 120, 170};
        theme.mountainBaseRow = 29.0;
        theme.mountainAmplitude = 2.0;
        theme.isNight = true;
        theme.hasNorthernLights = true;
    }
    else if (hill.country == "JPN")
    {
        // Night competition under the moon.
        theme.bannerColors = {flagWhite, flagRed, flagWhite};
        theme.skyTop = Color{10, 14, 40};
        theme.skyHorizon = Color{50, 60, 110};
        theme.mountain = Color{40, 50, 85};
        theme.mountainSnow = Color{150, 160, 200};
        theme.forest = Color{14, 34, 36};
        theme.snowSurface = Color{214, 222, 245};
        theme.deepSnow = Color{110, 128, 178};
        theme.isNight = true;
    }
    return theme;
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
    if (!theme.isNight)
    {
        return;
    }

    for (int star = 0; star < 45; ++star)
    {
        const unsigned randomValue = pseudoRandom(static_cast<unsigned>(star) * 2654435761U + 3U);
        const Color starColor = randomValue % 3 == 0 ? Color{255, 255, 220} : Color{150, 160, 200};
        setPixel(canvas, static_cast<int>(randomValue % canvasWidth), static_cast<int>((randomValue >> 10) % 22), starColor);
    }

    if (theme.hasNorthernLights)
    {
        // A green curtain waving across the sky, brightest at its lower edge.
        for (int column = 0; column < canvasWidth; ++column)
        {
            const int lowerEdgeRow = 9 + static_cast<int>(std::lround(3.0 * std::sin(column * 0.13) + std::sin(column * 0.41)));
            for (int height = 0; height < 6; ++height)
            {
                const int row = lowerEdgeRow - height;
                if (row >= 0)
                {
                    const Color glowColor = blendColors(canvas[row][column], Color{80, 235, 150}, 0.7 - height * 0.11);
                    canvas[row][column] = glowColor;
                }
            }
        }
        return;
    }

    // The moon.
    constexpr int moonColumn = 64;
    constexpr int moonRow = 7;
    for (int row = moonRow - 3; row <= moonRow + 3; ++row)
    {
        for (int column = moonColumn - 3; column <= moonColumn + 3; ++column)
        {
            const int distanceSquared = (row - moonRow) * (row - moonRow) + (column - moonColumn) * (column - moonColumn);
            if (distanceSquared <= 9)
            {
                setPixel(canvas, column, row, distanceSquared <= 2 ? Color{250, 248, 225} : Color{235, 230, 200});
            }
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

void enableTerminalColors()
{
#ifdef _WIN32
    // The classic Windows console needs this to understand color codes and half block characters.
    SetConsoleOutputCP(CP_UTF8);
    const HANDLE outputHandle = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD consoleMode = 0;
    if (outputHandle != INVALID_HANDLE_VALUE && GetConsoleMode(outputHandle, &consoleMode))
    {
        SetConsoleMode(outputHandle, consoleMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
#endif
}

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

void drawWindStreaks(PixelCanvas& canvas, const Wind& wind, const Hill& hill, int frameNumber)
{
    const bool isHeadwind = wind.direction == WindDirection::Headwind;
    const int streakCount = 2 + static_cast<int>(std::lround(wind.speedMetersPerSecond * 2.0));
    const int pixelsPerFrame = 1 + static_cast<int>(std::lround(wind.speedMetersPerSecond));

    for (int streak = 0; streak < streakCount; ++streak)
    {
        const unsigned randomValue = pseudoRandom(static_cast<unsigned>(streak) * 104729U + 17U);
        const int row = 2 + static_cast<int>(randomValue % 20);
        const int startColumn = static_cast<int>((randomValue >> 8) % canvasWidth);
        const int movedColumns = frameNumber * pixelsPerFrame;
        // Headwind blows against the jumper, so from right to left.
        int column = isHeadwind ? startColumn - movedColumns : startColumn + movedColumns;
        column = ((column % canvasWidth) + canvasWidth) % canvasWidth;

        for (int length = 0; length < 4; ++length)
        {
            const int streakColumn = column + length;
            if (row < calculateSlopeRow(std::min(streakColumn, canvasWidth - 1), hill) - 1)
            {
                setPixel(canvas, streakColumn, row, windStreakColor);
            }
        }
    }
}

void drawJumper(PixelCanvas& canvas, const CanvasPosition& skiPosition, JumperPose pose, int frameNumber)
{
    switch (pose)
    {
    case JumperPose::Inrun:
        drawSprite(canvas, inrunSprite, skiPosition, 3);
        break;
    case JumperPose::Flight:
        drawSprite(canvas, flightSprite, skiPosition, 6);
        break;
    case JumperPose::Landed:
        drawSprite(canvas, landedSprite, skiPosition, 3);
        break;
    case JumperPose::Tumbling:
        drawSprite(canvas, tumblingSprites[frameNumber % tumblingSprites.size()], skiPosition, 2);
        break;
    case JumperPose::Lying:
        drawSprite(canvas, lyingSprite, skiPosition, 4);
        break;
    }
}

void drawSnowSpray(PixelCanvas& canvas, const CanvasPosition& position, int frameNumber)
{
    for (int particle = 0; particle < 10; ++particle)
    {
        const unsigned randomValue = pseudoRandom(static_cast<unsigned>(particle * 31 + frameNumber * 977));
        const int columnOffset = -2 - static_cast<int>(randomValue % 7) - frameNumber;
        const int rowOffset = -1 - static_cast<int>((randomValue >> 8) % (4 + frameNumber));
        setPixel(canvas, position.column + columnOffset, position.row + rowOffset, snowSprayColor);
    }
}

std::string describeWind(const Wind& wind)
{
    const bool isHeadwind = wind.direction == WindDirection::Headwind;
    const int arrowCount = std::max(1, static_cast<int>(std::lround(wind.speedMetersPerSecond)));

    std::ostringstream description;
    description << std::string(arrowCount, isHeadwind ? '<' : '>') << " " << std::fixed << std::setprecision(1)
                << wind.speedMetersPerSecond << " m/s " << (isHeadwind ? "headwind" : "tailwind");
    return description.str();
}

std::string describeJumpResult(const JumpResult& result)
{
    std::ostringstream description;
    description << std::fixed << std::setprecision(1);
    description << "Distance: " << result.distanceMeters << " m | Notes:";
    for (double judgeNote : result.judgeNotes)
    {
        description << " " << judgeNote;
    }
    description << " | Points: " << result.totalPoints;

    if (result.hasFallen)
    {
        description << " | FALL";
    }
    if (result.isDisqualified)
    {
        description << " | DISQUALIFIED (suit)";
    }
    return description.str();
}

void playJumpAnimation(const JumpResult& result, const Hill& hill)
{
    enableTerminalColors();
    clearScreen();
    std::cout << "\033[?25l"; // hide the cursor while the animation runs

    const PixelCanvas hillCanvas = drawHillProfile(hill);
    std::ostringstream hillDescription;
    hillDescription << hill.city << " (" << hill.country << ")  K" << hill.constructionPoint << "  HS"
                    << hill.hillSize << "   Wind: " << describeWind(result.wind);
    const std::string hillCaption = hillDescription.str();
    int frameNumber = 0;

    auto showFrame = [&](PixelCanvas frame, const std::string& caption, std::chrono::milliseconds duration)
    {
        drawWindStreaks(frame, result.wind, hill, frameNumber++);
        printFrame(frame, caption);
        std::this_thread::sleep_for(duration);
    };

    // Inrun: the jumper starts at the top and speeds up towards the takeoff.
    const HillGeometry geometry = calculateHillGeometry(hill);
    for (int column = 3; column <= geometry.takeoffColumn; ++column)
    {
        PixelCanvas frame = hillCanvas;
        drawJumper(frame, {column, calculateSlopeRow(column, hill) - 1}, JumperPose::Inrun);
        const auto duration = column == 3 ? introFrameDuration : inrunFrameDuration;
        showFrame(frame, hillCaption + "\n", duration);
    }

    // Flight with a trail and a live distance counter.
    const std::vector<CanvasPosition> flightPath = calculateFlightPath(result.distanceMeters, hill);
    PixelCanvas canvasWithTrail = hillCanvas;
    for (std::size_t step = 0; step < flightPath.size(); ++step)
    {
        const double flownMeters = result.distanceMeters * static_cast<double>(step + 1) / flightPath.size();
        std::ostringstream distanceLine;
        distanceLine << std::fixed << std::setprecision(1) << "Distance: " << std::round(flownMeters * 2.0) / 2.0
                     << " m";

        PixelCanvas frame = canvasWithTrail;
        drawJumper(frame, flightPath[step], JumperPose::Flight);
        showFrame(frame, hillCaption + "\n" + distanceLine.str(), flightFrameDuration);
        setPixel(canvasWithTrail, flightPath[step].column, flightPath[step].row - 2, flightTrailColor);
    }

    // Landing: a telemark and a slow ride out, or a fall with the jumper tumbling down the slope.
    const std::string resultCaption = hillCaption + "\n" + describeJumpResult(result);
    CanvasPosition jumperPosition{flightPath.empty() ? geometry.landingSlopeStartColumn() : flightPath.back().column, 0};
    const int slideSteps = result.hasFallen ? tumblingFrames : outrunSlidePixels;
    for (int slideStep = 0; slideStep < slideSteps; ++slideStep)
    {
        jumperPosition.column = std::min(jumperPosition.column + 1, canvasWidth - 6);
        jumperPosition.row = calculateSlopeRow(jumperPosition.column, hill) - 1;

        PixelCanvas frame = canvasWithTrail;
        if (result.hasFallen)
        {
            drawJumper(frame, jumperPosition, JumperPose::Tumbling, slideStep);
            drawSnowSpray(frame, jumperPosition, slideStep % 4);
            showFrame(frame, resultCaption, tumblingFrameDuration);
        }
        else
        {
            drawJumper(frame, jumperPosition, JumperPose::Landed);
            if (slideStep < 4)
            {
                drawSnowSpray(frame, jumperPosition, slideStep);
            }
            showFrame(frame, resultCaption, landingFrameDuration + slideStep * std::chrono::milliseconds(12));
        }
    }

    PixelCanvas lastFrame = canvasWithTrail;
    drawJumper(lastFrame, jumperPosition, result.hasFallen ? JumperPose::Lying : JumperPose::Landed);
    showFrame(lastFrame, resultCaption, lastFrameDuration);
    std::cout << "\033[?25h" << std::flush;
}
