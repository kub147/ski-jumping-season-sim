#pragma once

#include "Types.hpp"

#include <random>
#include <vector>

// Every jumper who is not banned for doping takes two jumps; the entry holds the sum of both.
// The returned entries are already sorted and have their places assigned.
std::vector<CompetitionEntry> simulateCompetition(const std::vector<SkiJumper>& jumpers, const Hill& hill,
                                                  std::mt19937& randomEngine);

// A suit disqualification in either jump disqualifies the whole entry.
bool isEntryDisqualified(const CompetitionEntry& entry);

// Sorts by total points (highest first) with disqualified entries at the end and numbers the places
// from 1 to N. Classified jumpers with the same total share a place, as in a real competition.
void sortAndAssignPlaces(std::vector<CompetitionEntry>& entries);
