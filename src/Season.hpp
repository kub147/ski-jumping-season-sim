#pragma once

#include "Types.hpp"

#include <random>
#include <vector>

// Adds World Cup points for the competition places to seasonPoints. Disqualified entries get nothing.
void awardFisPoints(const std::vector<CompetitionEntry>& entries, std::vector<SkiJumper>& jumpers);

// One doping control per competition for every jumper who started. Returns the jumpers who were caught.
std::vector<int> runDopingControls(const std::vector<CompetitionEntry>& entries, const std::vector<SkiJumper>& jumpers,
                                   std::mt19937& randomEngine);

// A caught jumper is banned until the end of the season and loses all season and Four Hills points.
// Their entry is removed from this competition, so everybody behind them moves up a place.
void applyDopingBans(const std::vector<int>& caughtJumperIndices, std::vector<CompetitionEntry>& entries,
                     std::vector<SkiJumper>& jumpers);

// For Four Hills competitions adds the competition points (not FIS points) to fourHillsTotalPoints.
// A disqualified entry adds nothing.
void updateFourHillsStandings(const std::vector<CompetitionEntry>& entries, const Hill& hill,
                              std::vector<SkiJumper>& jumpers);

// Clears points and doping bans before a new season.
void resetSeasonState(std::vector<SkiJumper>& jumpers);

// Runs every competition of the calendar in order: jumps, doping controls, FIS points, Four Hills standings.
// When competitionResults is given, it receives the final results of every competition in calendar order.
// Every jumper gets a random season form, so the same jumper can have a great or a weak season.
void drawSeasonForm(std::vector<SkiJumper>& jumpers, std::mt19937& randomEngine);

void simulateSeason(std::vector<SkiJumper>& jumpers, const std::vector<Hill>& hills, std::mt19937& randomEngine,
                    std::vector<std::vector<CompetitionEntry>>* competitionResults = nullptr);

// Place of every jumper (same index as in jumpers) in the overall World Cup standings by seasonPoints
// and in the Four Hills standings by fourHillsTotalPoints. Equal points share a place.
// Jumpers banned for doping are not classified and get place 0.
std::vector<int> calculateOverallPlaces(const std::vector<SkiJumper>& jumpers);
std::vector<int> calculateFourHillsPlaces(const std::vector<SkiJumper>& jumpers);
