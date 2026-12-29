// uses-cert: stamp-file GOLD 51AE-910A-D089-211A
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
// uses-cert: stamp GOLD 7981-A77B-BAF5-83F8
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
// uses-cert: stamp GOLD DE8D-37A4-9901-E291
struct AfSettings {
    /// Following on or off.
    std::optional<AfFollow> follow{};
    /// Interval of the return to DAB.
    std::optional<DabReturnInterval> dabReturn{};
};

/// How often the radio looked for a better frequency and how often it moved.
// uses-cert: stamp GOLD 0D97-4DBE-305C-6013
struct AfCounts {
    /// Searches made.
    std::uint32_t hunts = 0;
    /// Changes of frequency made.
    std::uint32_t switches = 0;
};

/// The last change of frequency.
// uses-cert: stamp GOLD 8696-AC38-CA05-9E14
struct AfHop {
    /// Frequency left.
    core::Frequency<core::kHz> from{0};
    /// Frequency taken.
    core::Frequency<core::kHz> to{0};
};

/// Whether the radio plays in FM what it played in DAB.
enum class FmFallback : std::uint8_t { None, OnFm };

/// The return from the FM fallback to DAB.
// uses-cert: stamp GOLD 9CCA-8265-97FA-5CF1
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
// uses-cert: stamp GOLD FC08-0662-3A16-FC7F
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
// uses-cert: stamp GOLD 6543-4419-E75C-BFF9
struct DabReception {
    /// Quality of the fast information channel.
    std::optional<core::Ratio<core::percent>> ficQuality{};
    /// Information blocks with a wrong check since the tune.
    std::optional<std::uint32_t> fibErrors{};
    /// State of the fast information channel.
    std::optional<FicState> fic{};
};

/// The score of a signal and its judgement.
// uses-cert: stamp GOLD 8E3A-21C7-CECA-1DF6
struct SignalScore {
    /// Score of the signal.
    core::Ratio<core::percent> quality{0};
    /// Judgement of the score.
    SignalGrade grade = SignalGrade::None;
};

/// The last tune that worked and how long ago it ended.
// uses-cert: stamp GOLD D0EF-1A5D-E466-96A7
struct LastTune {
    /// The capacitor step of its command; empty when the chip chose it.
    std::optional<std::uint16_t> antcap{};
    /// The time since it ended.
    core::Delay<core::ms> since{0};
};

/// Whether the FM audio is played in stereo.
enum class FmAudioMode : std::uint8_t { Mono, Stereo };

/// Whether soft mute, high cut and blend have reached their targets.
enum class FmAudioSettling : std::uint8_t { Settling, Settled };

/// What the tuner does to the FM audio of the tuned channel.
// uses-cert: stamp GOLD 8CE1-8A0C-F4D1-DC31
struct FmAudioView {
    /// Stereo or mono.
    FmAudioMode mode = FmAudioMode::Mono;
    /// Stereo separation the blend leaves.
    core::Ratio<core::percent> separation{0};
    /// Audio cut-off of the high cut.
    core::Frequency<core::Hz> highCut{0};
    /// Attenuation of the soft mute.
    core::Level<core::dB> softMute{0};
    /// Whether every function has reached its target.
    FmAudioSettling settling = FmAudioSettling::Settling;
};

/// The level of a signal and its noise ratio. The app requires both: a
/// port gives them whenever it knows them.
// uses-cert: stamp GOLD 9C14-1C71-85F5-157C
struct SignalLevels {
    /// Signal strength.
    std::optional<core::Level<core::dBuV>> level{};
    /// Signal to noise ratio; the carrier to noise ratio in DAB.
    std::optional<core::Level<core::dB>> snr{};
};

/// The quality of the signal last measured.
// uses-cert: stamp GOLD FF00-9924-8AB3-AA5D
struct SignalQualityView {
    /// Band measured.
    TunerBand band = TunerBand::Fm;
    /// Locked or not.
    SignalLock lock = SignalLock::Unlocked;
    /// Level and noise ratio.
    SignalLevels strength{};
    /// The DAB measures.
    DabReception dab{};
    /// Score of the signal and its judgement.
    SignalScore score{};
    /// The last tune; empty before any.
    std::optional<LastTune> tune{};
    /// The FM audio; empty in DAB and when the tuner could not read it.
    std::optional<FmAudioView> fmAudio{};
};

}  // namespace api
