// uses-cert: stamp-file GOLD 410F-8141-7182-73FF
/// @file
/// The score of a reception, as the legacy firmware computed it.
#pragma once

#include "api/follow_views.hpp"

namespace radio_api {

/// Values of a measure that score nothing and the most.
// uses-cert: stamp GOLD 613A-D6A6-16CD-C665
struct ScoreRange {
    /// Scores nothing at or below this.
    int low;
    /// Scores the most at or above this.
    int high;
};

/// SNR of FM, in dB.
constexpr ScoreRange kFmSnrRange{3, 25};

/// Signal strength of FM, in dBuV.
constexpr ScoreRange kFmLevelRange{5, 45};

/// CNR of DAB, in dB.
constexpr ScoreRange kDabCnrRange{5, 25};

/// The whole of a score, in percent.
constexpr int kFullScore = 100;

/// Share of the SNR in the score of FM, the rest is the strength.
constexpr int kFmSnrShare = 60;

/// Share of the FIC in the score of DAB, the rest is the CNR.
constexpr int kDabFicShare = 70;

/// The most an FM station that is not locked may score.
constexpr int kUnlockedFmCap = 20;

/// The least score of a grade.
// uses-cert: stamp GOLD 4926-C7F3-C0CB-4B88
struct GradeFloor {
    /// The grade.
    api::SignalGrade grade;
    /// The least score that earns it.
    int score;
};

/// The grades, from the best; a lower score is SignalGrade::None.
constexpr GradeFloor kGradeFloors[] = {
    {api::SignalGrade::Excellent, 75},
    {api::SignalGrade::Good, 50},
    {api::SignalGrade::Fair, 25},
    {api::SignalGrade::Poor, 1},
};

}  // namespace radio_api
