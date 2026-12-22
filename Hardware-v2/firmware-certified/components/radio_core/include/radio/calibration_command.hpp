// uses-cert: stamp-file GOLD 71B1-61F0-7E55-A719
/// @file
/// The two calibration commands. Both are explicit: the radio never
/// calibrates by itself.
#pragma once

#include <cstdint>
#include <optional>
#include <variant>

#include "radio/crystal_types.hpp"
#include "radio/fm_frequency.hpp"

namespace radio {

/// Whether a measure may interrupt what plays.
enum class ListeningPolicy : std::uint8_t {
    /// A tuned radio refuses the measure.
    Keep,
    /// The measure may take the radio and give it back.
    Interrupt,
};

namespace command {

/// Measure the error on one or two FM stations and propose values. It
/// stores nothing.
// uses-cert: stamp GOLD FAE8-AF4E-A53D-7531
struct MeasureCrystal {
    /// The station.
    FmFrequency first;
    /// A second station, to find one that is off.
    std::optional<FmFrequency> second;
    /// Whether what plays may be interrupted.
    ListeningPolicy policy;
};

/// Boot with these values and store them. An empty member keeps the value
/// in use.
// uses-cert: stamp GOLD 91A7-1FFE-3AB1-46F8
struct ApplyCrystal {
    /// Bias current.
    std::optional<CrystalBias> bias;
    /// Crystal frequency.
    std::optional<CrystalFrequency> crystal;
    /// Trim.
    std::optional<CrystalTrim> trim;
};

/// One of the two.
using Calibration = std::variant<MeasureCrystal, ApplyCrystal>;

}  // namespace command
}  // namespace radio
