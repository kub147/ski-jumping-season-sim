#pragma once

#include "Types.hpp"

#include <random>
#include <vector>

// Every jumper who is not banned for doping takes two jumps; the entry holds the sum of both.
std::vector<CompetitionEntry> simulateCompetition(const std::vector<SkiJumper>& jumpers, const Hill& hill,
                                                  std::mt19937& randomEngine);
