#include "JumpSimulation.hpp"

#include <algorithm>
#include <cmath>

Wind generateRandomWind(std::mt19937& randomEngine)
{
    constexpr double maxWindSpeedMetersPerSecond = 3.0;

    std::bernoulli_distribution isHeadwindDistribution(0.5);
    std::uniform_real_distribution<double> speedDistribution(0.0, maxWindSpeedMetersPerSecond);

    Wind wind;
    wind.direction = isHeadwindDistribution(randomEngine) ? WindDirection::Headwind : WindDirection::Tailwind;
    wind.speedMetersPerSecond = speedDistribution(randomEngine);
    return wind;
}

double calculateWindDistanceEffect(const Wind& wind, const SkiJumper& jumper)
{
    // Headwind lifts the skis, a good wind jumper makes more of it.
    constexpr double headwindMetersPerMeterPerSecond = 4.0;
    // Tailwind pushes the jumper down, nobody can do much about it.
    constexpr double tailwindMetersPerMeterPerSecond = 2.5;

    if (wind.direction == WindDirection::Headwind)
    {
        return wind.speedMetersPerSecond * headwindMetersPerMeterPerSecond * jumper.windSkill;
    }
    return -wind.speedMetersPerSecond * tailwindMetersPerMeterPerSecond;
}

double calculateBodyMassIndex(const SkiJumper& jumper)
{
    const double heightMeters = jumper.heightCm / 100.0;
    return jumper.weightKg / (heightMeters * heightMeters);
}

double calculateWeightDistanceBonus(const SkiJumper& jumper)
{
    constexpr double referenceBodyMassIndex = 20.0;
    constexpr double metersPerBodyMassIndexPoint = 1.5;
    constexpr double maxBonusMeters = 4.0;

    const double bonusMeters =
        (referenceBodyMassIndex - calculateBodyMassIndex(jumper)) * metersPerBodyMassIndexPoint;
    return std::clamp(bonusMeters, -maxBonusMeters, maxBonusMeters);
}

double generateDailyFormMeters(std::mt19937& randomEngine)
{
    constexpr double dailyFormStandardDeviationMeters = 5.0;

    std::normal_distribution<double> dailyFormDistribution(0.0, dailyFormStandardDeviationMeters);
    return dailyFormDistribution(randomEngine);
}

double calculateDistance(const SkiJumper& jumper, const Hill& hill, const Wind& wind, double dailyFormMeters,
                         std::mt19937& randomEngine)
{
    constexpr double distanceNoiseStandardDeviation = 6.0;
    constexpr double dopingBonusMeters = 2.0;

    std::normal_distribution<double> noiseDistribution(0.0, distanceNoiseStandardDeviation);

    double distanceMeters = hill.constructionPoint * jumper.strength;
    distanceMeters += dailyFormMeters;
    distanceMeters += noiseDistribution(randomEngine);
    distanceMeters += calculateWindDistanceEffect(wind, jumper);
    distanceMeters += calculateWeightDistanceBonus(jumper);
    if (jumper.usesDoping)
    {
        distanceMeters += dopingBonusMeters;
    }

    // Results are measured in half meters.
    distanceMeters = std::round(distanceMeters * 2.0) / 2.0;
    return std::max(distanceMeters, 0.0);
}

double calculateMeterValue(const Hill& hill)
{
    if (hill.constructionPoint < 100.0)
    {
        return 2.0;
    }
    if (hill.constructionPoint >= 170.0)
    {
        return 1.2;
    }
    return 1.8;
}

double calculateDistancePoints(double distanceMeters, const Hill& hill)
{
    const bool isSkiFlyingHill = hill.constructionPoint >= 170.0;
    const double pointsForConstructionPoint = isSkiFlyingHill ? 120.0 : 60.0;

    const double distancePoints =
        pointsForConstructionPoint + (distanceMeters - hill.constructionPoint) * calculateMeterValue(hill);
    return std::max(distancePoints, 0.0);
}

double calculateWindCompensation(const Wind& wind, const Hill& hill)
{
    SkiJumper averageWindJumper;
    averageWindJumper.windSkill = 0.5;

    // A good wind jumper still gains on headwind, because only the average effect is compensated.
    const double averageWindEffectMeters = calculateWindDistanceEffect(wind, averageWindJumper);
    return -averageWindEffectMeters * calculateMeterValue(hill);
}

bool didJumperFall(double distanceMeters, const Hill& hill, std::mt19937& randomEngine)
{
    constexpr double baseFallProbability = 0.01;
    constexpr double extraFallProbabilityPerMeterOverHillSize = 0.005;
    constexpr double maxFallProbability = 0.5;

    double fallProbability = baseFallProbability;
    if (distanceMeters > hill.hillSize)
    {
        fallProbability += (distanceMeters - hill.hillSize) * extraFallProbabilityPerMeterOverHillSize;
    }
    fallProbability = std::min(fallProbability, maxFallProbability);

    std::bernoulli_distribution fallDistribution(fallProbability);
    return fallDistribution(randomEngine);
}

std::array<double, 5> generateJudgeNotes(const SkiJumper& jumper, bool hasFallen, std::mt19937& randomEngine)
{
    constexpr double lowestNote = 14.0;
    constexpr double highestNote = 20.0;
    constexpr double lowestNoteAfterFall = 8.0;
    constexpr double highestNoteAfterFall = 11.0;
    constexpr double noteStandardDeviation = 0.6;

    const double expectedNote = lowestNote + (highestNote - lowestNote) * jumper.styleSkill;
    std::normal_distribution<double> noteDistribution(expectedNote, noteStandardDeviation);
    std::uniform_real_distribution<double> noteAfterFallDistribution(lowestNoteAfterFall, highestNoteAfterFall);

    std::array<double, 5> judgeNotes{};
    for (double& judgeNote : judgeNotes)
    {
        double note = 0.0;
        if (hasFallen)
        {
            note = noteAfterFallDistribution(randomEngine);
        }
        else
        {
            note = std::clamp(noteDistribution(randomEngine), lowestNote, highestNote);
        }
        // Judges give notes in half points.
        judgeNote = std::round(note * 2.0) / 2.0;
    }
    return judgeNotes;
}

double calculateStyleNoteTotal(const std::array<double, 5>& judgeNotes)
{
    std::array<double, 5> sortedNotes = judgeNotes;
    std::sort(sortedNotes.begin(), sortedNotes.end());

    // The highest and the lowest note are dropped, the middle three count.
    return sortedNotes[1] + sortedNotes[2] + sortedNotes[3];
}

bool isDisqualifiedForSuit(const SkiJumper& jumper, std::mt19937& randomEngine)
{
    constexpr double suitControlStrictness = 0.03;

    const double disqualificationProbability = std::clamp(suitControlStrictness * jumper.suitRiskLevel, 0.0, 1.0);
    std::bernoulli_distribution disqualificationDistribution(disqualificationProbability);
    return disqualificationDistribution(randomEngine);
}

bool isCaughtOnDopingControl(const SkiJumper& jumper, std::mt19937& randomEngine)
{
    constexpr double dopingDetectionProbability = 0.12;

    if (!jumper.usesDoping)
    {
        return false;
    }
    std::bernoulli_distribution detectionDistribution(dopingDetectionProbability);
    return detectionDistribution(randomEngine);
}

JumpResult simulateSingleJump(const SkiJumper& jumper, const Hill& hill, double dailyFormMeters,
                              std::mt19937& randomEngine)
{
    JumpResult result;
    result.wind = generateRandomWind(randomEngine);
    result.distanceMeters = calculateDistance(jumper, hill, result.wind, dailyFormMeters, randomEngine);
    result.hasFallen = didJumperFall(result.distanceMeters, hill, randomEngine);
    result.distancePoints = calculateDistancePoints(result.distanceMeters, hill);
    result.judgeNotes = generateJudgeNotes(jumper, result.hasFallen, randomEngine);
    result.styleNoteTotal = calculateStyleNoteTotal(result.judgeNotes);
    result.windCompensation = calculateWindCompensation(result.wind, hill);
    result.isDisqualified = isDisqualifiedForSuit(jumper, randomEngine);

    if (result.isDisqualified)
    {
        result.totalPoints = 0.0;
    }
    else
    {
        result.totalPoints = std::max(result.distancePoints + result.styleNoteTotal + result.windCompensation, 0.0);
    }
    return result;
}
