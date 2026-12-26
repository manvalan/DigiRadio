// uses-cert: stamp-file GOLD 0CA8-E605-6446-4F76
/// @file
/// The factory offset of the die sensor of the ESP32, read once from the
/// eFuse and never written (taratura-temperatura-chip.md).
#pragma once

#include <cstdint>
#include <optional>

#include "core/quantity.hpp"
#include "core/units.hpp"
#include "platform/platform_error.hpp"

namespace power {

/// The raw 32-bit word of the eFuse that holds the field.
// uses-cert: stamp GOLD C683-89B5-24CD-F203
struct CalibrationWord {
    /// The bits as read.
    std::uint32_t bits;
};

/// What the word says of the calibration.
enum class CalibrationState : std::uint8_t {
    /// No word, or a field of zero: nothing to correct.
    Absent,
    /// A plausible offset.
    Read,
    /// An offset beyond kDieOffsetPlausible: not used.
    Invalid,
};

/// The calibration of the die sensor as read at the start.
// uses-cert: stamp GOLD 52F6-2280-2BA8-6439
struct DieCalibration {
    /// What the word says.
    CalibrationState state{CalibrationState::Absent};
    /// The word, when the read succeeded.
    std::optional<CalibrationWord> word{};
    /// The offset to subtract from a reading; only when Read.
    std::optional<core::TemperatureInterval<core::ddegC>> offset{};
};

/// The calibration a read gave: sign and magnitude, tenths of a degree.
[[nodiscard]] DieCalibration parseDieCalibration(
    const platform::PlatformResult<CalibrationWord>& read) noexcept;

}  // namespace power
