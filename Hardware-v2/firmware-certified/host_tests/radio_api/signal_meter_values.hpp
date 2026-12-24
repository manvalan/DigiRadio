// uses-cert: stamp-file GOLD AAD0-D1CB-7816-3365
/// @file
/// The receptions at the edges of the score, and what they earn.
#pragma once

#include <cstdint>

#include "api/follow_views.hpp"

namespace radio_test {

/// A DAB reception and the score it earns.
// uses-cert: stamp GOLD 01A3-7897-21A8-840D
struct DabScoreCase {
    int fic;
    int cnr;
    int score;
    api::SignalGrade grade;
};

/// Each side of the floor of every grade.
constexpr DabScoreCase kDabScoreCases[] = {
    {65, 25, 75, api::SignalGrade::Excellent},
    {64, 25, 74, api::SignalGrade::Good},
    {29, 25, 50, api::SignalGrade::Good},
    {28, 25, 49, api::SignalGrade::Fair},
    {36, 5, 25, api::SignalGrade::Fair},
    {35, 5, 24, api::SignalGrade::Poor},
    {2, 5, 1, api::SignalGrade::Poor},
    {1, 5, 0, api::SignalGrade::None},
};

/// An FM reception and the score it earns.
// uses-cert: stamp GOLD 3C3F-8007-1F7E-74F3
struct FmScoreCase {
    std::int8_t snr;
    std::int8_t rssi;
    int score;
};

/// The ends of both ranges, and beyond them.
constexpr FmScoreCase kFmScoreCases[] = {
    {25, 45, 100}, {40, 60, 100}, {3, 5, 0},
    {-5, -5, 0},   {3, 45, 40},   {25, 5, 60},
};

/// A strong FM reception.
constexpr std::int8_t kCappedSnr = 25;
constexpr std::int8_t kCappedRssi = 45;

/// The most an FM station that is not locked scores.
constexpr int kUnlockedScore = 20;

/// Errors counted in the FIC.
constexpr std::uint16_t kFibErrorCount = 7;

}  // namespace radio_test
