#pragma once

#include "Types.hpp"

#include <array>
#include <random>

Wind generateRandomWind(std::mt19937& randomEngine);
double calculateWindDistanceEffect(const Wind& wind, const SkiJumper& jumper);

double calculateBodyMassIndex(const SkiJumper& jumper);
double calculateWeightDistanceBonus(const SkiJumper& jumper);

// Daily form is drawn once per competition, so both jumps of one jumper share it.
double generateDailyFormMeters(std::mt19937& randomEngine);
double calculateDistance(const SkiJumper& jumper, const Hill& hill, const Wind& wind, double dailyFormMeters,
                         std::mt19937& randomEngine);
double calculateMeterValue(const Hill& hill);
double calculateDistancePoints(double distanceMeters, const Hill& hill);
// Points that cancel the wind effect of an average jumper: headwind takes points away, tailwind adds them.
double calculateWindCompensation(const Wind& wind, const Hill& hill);
bool didJumperFall(double distanceMeters, const Hill& hill, std::mt19937& randomEngine);

std::array<double, 5> generateJudgeNotes(const SkiJumper& jumper, bool hasFallen, std::mt19937& randomEngine);
double calculateStyleNoteTotal(const std::array<double, 5>& judgeNotes);

bool isDisqualifiedForSuit(const SkiJumper& jumper, std::mt19937& randomEngine);
bool isCaughtOnDopingControl(const SkiJumper& jumper, std::mt19937& randomEngine);

JumpResult simulateSingleJump(const SkiJumper& jumper, const Hill& hill, double dailyFormMeters,
                              std::mt19937& randomEngine);
