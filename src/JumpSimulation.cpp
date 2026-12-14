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
