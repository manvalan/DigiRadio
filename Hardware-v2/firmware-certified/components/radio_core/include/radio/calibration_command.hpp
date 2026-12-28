// uses-cert: stamp-file GOLD 051E-3B6C-3B74-B922
/// @file
/// The three calibration commands. All are explicit: the radio never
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
// uses-cert: stamp GOLD 0404-84CA-B23D-0839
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
// uses-cert: stamp GOLD E0EA-A9B1-2EA8-445C
struct ApplyCrystal {
    /// Bias current.
    std::optional<CrystalBias> bias;
    /// Crystal frequency.
    std::optional<CrystalFrequency> crystal;
    /// Trim.
    std::optional<CrystalTrim> trim;
};

/// Erase the NVS record: the values without it are in use from the next
/// boot of the chip. The EEPROM record is never written.
// uses-cert: stamp GOLD EF13-59AA-1E13-B75A
struct ForgetCrystal {};

/// One of the three.
using Calibration = std::variant<MeasureCrystal, ApplyCrystal, ForgetCrystal>;

}  // namespace command
}  // namespace radio
