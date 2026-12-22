// uses-cert: stamp-file GOLD 3301-4165-0A26-0B50
/// @file
/// The crystal calibration as the HTTP layer sees it.
#pragma once

#include <cstdint>
#include <optional>

#include "api/calibration_constants.hpp"
#include "core/bounded.hpp"
#include "core/quantity.hpp"

namespace api {

/// Range of IBIAS.
// uses-cert: stamp GOLD CF83-1D7D-A5DE-239D
struct CrystalBiasSettingRange {
    /// Smallest value.
    static constexpr std::uint8_t kMin = 0;
    /// Largest value.
    static constexpr std::uint8_t kMax = kCrystalBiasSettingMax;
};

/// Range of CTUN.
// uses-cert: stamp GOLD 1DE3-4692-4C58-615C
struct CrystalTrimSettingRange {
    /// Smallest value.
    static constexpr std::uint8_t kMin = 0;
    /// Largest value.
    static constexpr std::uint8_t kMax = kCrystalTrimSettingMax;
};

/// The "ibias" member.
using CrystalBiasSetting =
    core::Bounded<std::uint8_t, CrystalBiasSettingRange>;

/// The "ctun" member.
using CrystalTrimSetting =
    core::Bounded<std::uint8_t, CrystalTrimSettingRange>;

/// Whether the measure may interrupt what plays ("interrupt").
enum class InterruptChoice : std::uint8_t { Keep, Interrupt };

/// Body of the measure route.
// uses-cert: stamp GOLD BBCF-0BC2-F5EC-884E
struct CrystalMeasureRequest {
    /// "frequency_khz".
    core::Frequency<core::kHz> first;
    /// "second_frequency_khz".
    std::optional<core::Frequency<core::kHz>> second;
    /// "interrupt", Keep when left out.
    InterruptChoice interrupt;
};

/// Body of the apply route; an empty member keeps the value in use.
// uses-cert: stamp GOLD 983D-51A0-6BED-9C1C
struct CrystalChange {
    /// "ibias".
    std::optional<CrystalBiasSetting> bias;
    /// "xtal_freq_hz"; refused when outside what the chip accepts.
    std::optional<core::Frequency<core::Hz>> crystal;
    /// "ctun".
    std::optional<CrystalTrimSetting> trim;
};

/// The three values of the crystal.
// uses-cert: stamp GOLD 65B3-3FA4-2761-0AC7
struct CrystalValuesView {
    /// "ibias".
    CrystalBiasSetting bias;
    /// "xtal_freq_hz".
    core::Frequency<core::Hz> crystal;
    /// "ctun".
    CrystalTrimSetting trim;
};

/// What happened to what played ("restore": ok, failed or none).
enum class RestoreView : std::uint8_t { Ok, Failed, None };

/// Whether the proposal differs from the values in use ("unchanged").
enum class ProposalView : std::uint8_t { Changes, Unchanged };

/// Stations the measure used ("stations").
enum class StationsView : std::uint8_t { One, Two };

/// Answer of the measure route.
// uses-cert: stamp GOLD 00D1-ACF8-B0F0-2154
struct CrystalProposalView {
    /// The proposed values.
    CrystalValuesView proposed;
    /// "freqoff_ppm".
    core::Deviation<core::ppm> measured;
    /// "unchanged".
    ProposalView kind;
    /// "stations".
    StationsView stations;
    /// "restore".
    RestoreView restore;
};

/// Whether the values were stored ("persisted").
enum class PersistedView : std::uint8_t { Persisted, NotPersisted };

/// Answer of the apply route.
// uses-cert: stamp GOLD 6D5B-E47C-C6BB-D738
struct CrystalAppliedView {
    /// The values now in use.
    CrystalValuesView applied;
    /// "persisted".
    PersistedView persisted;
    /// "restore".
    RestoreView restore;
};

}  // namespace api
