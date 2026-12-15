#pragma once

#include <array>
#include <string>

struct Hill
{
    std::string city;
    std::string country;
    double hillSize = 0.0;
    double constructionPoint = 0.0;
    bool isFourHillsTournament = false;
};

struct SkiJumper
{
    std::string firstName;
    std::string lastName;
    std::string country;
    double strength = 1.0;
    double styleSkill = 0.5;
    double windSkill = 0.5;
    double weightKg = 60.0;
    double heightCm = 175.0;
    double suitRiskLevel = 0.0;
    bool usesDoping = false;

    int seasonPoints = 0;
    double seasonFormMeters = 0.0; // drawn at the start of every season, some seasons go better than others
    double fourHillsTotalPoints = 0.0;
    bool isBannedForDoping = false;
};

enum class WindDirection
{
    Headwind,
    Tailwind
};

struct Wind
{
    WindDirection direction = WindDirection::Headwind;
    double speedMetersPerSecond = 0.0;
};

struct JumpResult
{
    Wind wind;
    double distanceMeters = 0.0;
    double distancePoints = 0.0;
    std::array<double, 5> judgeNotes{};
    double styleNoteTotal = 0.0;
    double windCompensation = 0.0;
    double totalPoints = 0.0;
    bool hasFallen = false;
    bool isDisqualified = false;
};

struct CompetitionEntry
{
    int jumperIndex = 0;
    JumpResult firstJump;
    JumpResult secondJump;
    double totalPoints = 0.0;
    int place = 0;
};
