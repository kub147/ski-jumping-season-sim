#pragma once

#include "Types.hpp"

#include <array>
#include <random>

Wind generateRandomWind(std::mt19937& randomEngine);
double calculateWindDistanceEffect(const Wind& wind, const SkiJumper& jumper);

double calculateBodyMassIndex(const SkiJumper& jumper);
double calculateWeightDistanceBonus(const SkiJumper& jumper);

double calculateDistance(const SkiJumper& jumper, const Hill& hill, const Wind& wind, std::mt19937& randomEngine);
double calculateDistancePoints(double distanceMeters, const Hill& hill);
bool didJumperFall(double distanceMeters, const Hill& hill, std::mt19937& randomEngine);

std::array<double, 5> generateJudgeNotes(const SkiJumper& jumper, bool hasFallen, std::mt19937& randomEngine);
double calculateStyleNoteTotal(const std::array<double, 5>& judgeNotes);

bool isDisqualifiedForSuit(const SkiJumper& jumper, std::mt19937& randomEngine);
bool isCaughtOnDopingControl(const SkiJumper& jumper, std::mt19937& randomEngine);

JumpResult simulateSingleJump(const SkiJumper& jumper, const Hill& hill, std::mt19937& randomEngine);
