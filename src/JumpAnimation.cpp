#include "JumpAnimation.hpp"

#include <iostream>

namespace
{
constexpr int canvasWidth = 78;
constexpr int canvasHeight = 20;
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
