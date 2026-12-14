#pragma once

#include "Types.hpp"

#include <random>

Wind generateRandomWind(std::mt19937& randomEngine);
double calculateWindDistanceEffect(const Wind& wind, const SkiJumper& jumper);

double calculateBodyMassIndex(const SkiJumper& jumper);
double calculateWeightDistanceBonus(const SkiJumper& jumper);

double calculateDistance(const SkiJumper& jumper, const Hill& hill, const Wind& wind, std::mt19937& randomEngine);
double calculateDistancePoints(double distanceMeters, const Hill& hill);
bool didJumperFall(double distanceMeters, const Hill& hill, std::mt19937& randomEngine);
