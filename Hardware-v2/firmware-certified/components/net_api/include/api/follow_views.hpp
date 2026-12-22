// uses-cert: stamp-file GOLD 35AB-420D-46D0-4706
/// @file
/// The alternate frequency following and the signal quality as the HTTP
/// layer sees them.
#pragma once

#include <cstdint>
#include <optional>

#include "api/follow_constants.hpp"
#include "api/tuner_views.hpp"
#include "core/bounded.hpp"
#include "core/quantity.hpp"
#include "svc/minute_unit.hpp"

namespace api {

/// Whether the radio follows the alternate frequencies.
enum class AfFollow : std::uint8_t { Enabled, Disabled };

/// Intervals between two tries to return to DAB.
// uses-cert: stamp GOLD 9099-322A-660B-B6A4
struct DabReturnRange {
    /// Never tries.
    static constexpr core::Delay<svc::minute> kMin{0};
    /// Longest interval.
    static constexpr core::Delay<svc::minute> kMax{kMaxDabReturnMinutes};
};

/// Interval between two tries to return to DAB.
using DabReturnInterval =
    core::Bounded<core::Delay<svc::minute>, DabReturnRange>;

/// What a request changes; it holds at least one of the two.
// uses-cert: stamp GOLD 2B84-B9A3-29F7-5E83
struct AfSettings {
    /// Following on or off.
    std::optional<AfFollow> follow{};
    /// Interval of the return to DAB.
    std::optional<DabReturnInterval> dabReturn{};
};

/// How often the radio looked for a better frequency and how often it moved.
// uses-cert: stamp GOLD 0CC0-3180-4FFF-AD2D
struct AfCounts {
    /// Searches made.
    std::uint32_t hunts = 0;
    /// Changes of frequency made.
    std::uint32_t switches = 0;
};

/// The last change of frequency.
// uses-cert: stamp GOLD CC10-0F37-1B59-5B0A
struct AfHop {
    /// Frequency left.
    core::Frequency<core::kHz> from{0};
    /// Frequency taken.
    core::Frequency<core::kHz> to{0};
};

/// Whether the radio plays in FM what it played in DAB.
enum class FmFallback : std::uint8_t { None, OnFm };

/// The return from the FM fallback to DAB.
// uses-cert: stamp GOLD CD9F-448B-3507-5389
struct DabReturnState {
    /// Interval between two tries.
    DabReturnInterval interval =
        DabReturnInterval::fixed(core::Delay<svc::minute>{0});
    /// Whether the radio is on the fallback now.
    FmFallback fallback = FmFallback::None;
    /// Returns made.
    std::uint32_t returns = 0;
};

/// The counters of the following.
// uses-cert: stamp GOLD 61F2-D24D-8277-9864
struct AfStatsView {
    /// Following on or off.
    AfFollow follow = AfFollow::Disabled;
    /// Counters in FM.
    AfCounts fm;
    /// Last change in FM; absent before the first.
    std::optional<AfHop> last{};
    /// Counters in DAB.
    AfCounts dab;
    /// The return to DAB.
    DabReturnState back;
};

/// Whether a signal is locked.
enum class SignalLock : std::uint8_t { Unlocked, Locked };

/// Judgement of a signal.
enum class SignalGrade : std::uint8_t { None, Poor, Fair, Good, Excellent };

/// Whether the fast information channel can be read now.
enum class FicState : std::uint8_t { Readable, Unreadable };

/// What only DAB measures; each value is absent in FM.
// uses-cert: stamp GOLD E40C-D450-B80B-7DF8
struct DabReception {
    /// Quality of the fast information channel.
    std::optional<core::Ratio<core::percent>> ficQuality{};
    /// Information blocks with a wrong check since the tune.
    std::optional<std::uint32_t> fibErrors{};
    /// State of the fast information channel.
    std::optional<FicState> fic{};
};

/// The quality of the signal last measured. The app requires the level and
/// the signal to noise ratio: a port gives them whenever it knows them.
// uses-cert: stamp GOLD 1287-CDF7-B947-6498
struct SignalQualityView {
    /// Band measured.
    TunerBand band = TunerBand::Fm;
    /// Locked or not.
    SignalLock lock = SignalLock::Unlocked;
    /// Signal strength.
    std::optional<core::Level<core::dBuV>> level{};
    /// Signal to noise ratio; the carrier to noise ratio in DAB.
    std::optional<core::Level<core::dB>> snr{};
    /// The DAB measures.
    DabReception dab{};
    /// Score of the signal.
    core::Ratio<core::percent> quality{0};
    /// Judgement of the score.
    SignalGrade grade = SignalGrade::None;
};

}  // namespace api
