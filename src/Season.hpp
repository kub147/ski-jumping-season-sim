#pragma once

#include "Types.hpp"

#include <vector>

// Adds World Cup points for the competition places to seasonPoints. Disqualified entries get nothing.
void awardFisPoints(const std::vector<CompetitionEntry>& entries, std::vector<SkiJumper>& jumpers);
