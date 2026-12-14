#pragma once

#include "Types.hpp"

#include <random>

Wind generateRandomWind(std::mt19937& randomEngine);
double calculateWindDistanceEffect(const Wind& wind, const SkiJumper& jumper);
