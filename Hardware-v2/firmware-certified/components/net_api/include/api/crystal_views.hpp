// uses-cert: stamp-file GOLD 55CE-CC4C-AD91-F707
/// @file
/// The crystal calibration as the HTTP layer sees it.
#pragma once

#include <cstdint>
#include <optional>

#include "api/crystal_constants.hpp"
#include "core/bounded.hpp"
#include "core/id.hpp"
#include "core/quantity.hpp"

namespace api {

/// Family of the oscillator bias settings.
// uses-cert: stamp GOLD C1F0-EC1F-5D76-B28F
struct CrystalBiasTag {
    /// Integer that holds the number.
    using Rep = std::uint8_t;
};

/// Family of the tuning capacitor settings.
// uses-cert: stamp GOLD 3C86-3B29-02B9-D71A
struct CrystalTrimTag {
    /// Integer that holds the number.
    using Rep = std::uint8_t;
};

/// Oscillator bias settings.
// uses-cert: stamp GOLD 5675-9BBA-4CCB-F738
struct CrystalBiasSettingRange {
    /// Lowest.
    static constexpr core::Id<CrystalBiasTag> kMin{kMinCrystalBias};
    /// Highest.
    static constexpr core::Id<CrystalBiasTag> kMax{kMaxCrystalBias};
};

/// Tuning capacitor settings.
// uses-cert: stamp GOLD F5E2-0A2F-AF1C-438D
struct CrystalTrimSettingRange {
    /// Lowest.
    static constexpr core::Id<CrystalTrimTag> kMin{kMinCrystalTrim};
    /// Highest.
    static constexpr core::Id<CrystalTrimTag> kMax{kMaxCrystalTrim};
};

/// Crystal frequencies taken.
// uses-cert: stamp GOLD 5D50-FE70-B696-C1C9
struct CrystalFrequencySettingRange {
    /// Lowest.
    static constexpr core::Frequency<core::Hz> kMin{kMinCrystalHz};
    /// Highest.
    static constexpr core::Frequency<core::Hz> kMax{kMaxCrystalHz};
};

/// Oscillator bias (IBIAS).
using CrystalBiasSetting =
    core::Bounded<core::Id<CrystalBiasTag>, CrystalBiasSettingRange>;

/// Tuning capacitor (CTUN).
using CrystalTrimSetting =
    core::Bounded<core::Id<CrystalTrimTag>, CrystalTrimSettingRange>;

/// Frequency the radio is told its crystal has.
using CrystalFrequencySetting =
    core::Bounded<core::Frequency<core::Hz>, CrystalFrequencySettingRange>;

/// The three values of a crystal calibration.
// uses-cert: stamp GOLD C186-C26A-28F1-8A24
struct CrystalChange {
    /// Crystal frequency.
    CrystalFrequencySetting frequency;
    /// Oscillator bias.
    CrystalBiasSetting bias;
    /// Tuning capacitor.
    CrystalTrimSetting trim;
};

/// Whether the measure may stop what is playing.
enum class ListeningPolicy : std::uint8_t { Keep, Interrupt };

/// What to measure the crystal against.
// uses-cert: stamp GOLD 1DC7-2432-C623-2B6C
struct CrystalMeasureRequest {
    /// Strong FM station.
    core::Frequency<core::kHz> first{0};
    /// A second station, to find a transmitter that is off.
    std::optional<core::Frequency<core::kHz>> second{};
    /// What to do when the radio is playing.
    ListeningPolicy policy = ListeningPolicy::Keep;
};

/// Stations a measure used.
enum class StationCount : std::uint8_t { One = 1, Two = 2 };

/// Whether the proposal differs from the values in use.
enum class ProposalChange : std::uint8_t { Changed, Unchanged };

/// Whether what played before the measure came back.
enum class RestoreOutcome : std::uint8_t { Restored, Failed, Nothing };

/// The result of a measure: a proposal that nothing has stored.
// uses-cert: stamp GOLD B929-C9F2-7425-C933
struct CrystalProposalView {
    /// Measured offset of the reference.
    core::Deviation<core::ppm> offset{0};
    /// Stations used.
    StationCount stations = StationCount::One;
    /// Whether it differs from the values in use.
    ProposalChange change = ProposalChange::Unchanged;
    /// What happened to the listening.
    RestoreOutcome restore = RestoreOutcome::Nothing;
    /// The values proposed.
    CrystalChange proposed;
};

/// Whether the values applied were also saved.
enum class PersistOutcome : std::uint8_t { Persisted, NotPersisted };

/// A crystal calibration the radio runs with now.
// uses-cert: stamp GOLD 644F-B5A9-91CF-1EE4
struct CrystalAppliedView {
    /// The values in use.
    CrystalChange applied;
    /// Whether they are kept over a restart.
    PersistOutcome persisted = PersistOutcome::NotPersisted;
};

}  // namespace api
