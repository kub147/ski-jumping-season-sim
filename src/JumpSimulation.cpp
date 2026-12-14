#include "JumpSimulation.hpp"

#include <algorithm>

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
