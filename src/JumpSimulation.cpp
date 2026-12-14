#include "JumpSimulation.hpp"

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
