// uses-cert: stamp-file GOLD F640-AA34-570D-D01D
/// @file
/// Typed values of a measure of the tuner, FM or DAB.
#pragma once

#include <cstdint>

namespace radio {

/// Signal strength as the chip measures it.
// uses-cert: stamp GOLD 9878-F9A5-E510-1E27
struct SignalStrength {
    /// In dBuV.
    std::int8_t dbuv{0};

    /// Same strength.
    [[nodiscard]] bool operator==(const SignalStrength&) const noexcept =
        default;
};

/// Whether the chip holds what it measured usable by its thresholds.
enum class SignalValidity : std::uint8_t { Invalid, Valid };

/// Whether the chip has acquired the DAB ensemble.
enum class Acquisition : std::uint8_t { Searching, Acquired };

}  // namespace radio
