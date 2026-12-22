// uses-cert: stamp-file GOLD DD66-3AE8-9977-2F60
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
// uses-cert: stamp GOLD 67FE-5100-D0E9-C939
struct CrystalBiasTag {
    /// Integer that holds the number.
    using Rep = std::uint8_t;
};

/// Family of the tuning capacitor settings.
// uses-cert: stamp GOLD BFDB-7C37-E63D-BA33
struct CrystalTrimTag {
    /// Integer that holds the number.
    using Rep = std::uint8_t;
};

/// Oscillator bias settings.
// uses-cert: stamp GOLD CB5E-10F3-7810-DB5A
struct CrystalBiasSettingRange {
    /// Lowest.
    static constexpr core::Id<CrystalBiasTag> kMin{kMinCrystalBias};
    /// Highest.
    static constexpr core::Id<CrystalBiasTag> kMax{kMaxCrystalBias};
};

/// Tuning capacitor settings.
// uses-cert: stamp GOLD 3D0E-BEFF-F94A-3CBC
struct CrystalTrimSettingRange {
    /// Lowest.
    static constexpr core::Id<CrystalTrimTag> kMin{kMinCrystalTrim};
    /// Highest.
    static constexpr core::Id<CrystalTrimTag> kMax{kMaxCrystalTrim};
};

/// Crystal frequencies taken.
// uses-cert: stamp GOLD 1182-E644-B9A5-99E3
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
// uses-cert: stamp GOLD 751D-DAF1-62EF-A6D1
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
// uses-cert: stamp GOLD 98E4-6837-0A60-1C73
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
// uses-cert: stamp GOLD 6BB6-C2B0-B041-AE24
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
// uses-cert: stamp GOLD B3CE-66BD-FEA9-D70C
struct CrystalAppliedView {
    /// The values in use.
    CrystalChange applied;
    /// Whether they are kept over a restart.
    PersistOutcome persisted = PersistOutcome::NotPersisted;
};

}  // namespace api
