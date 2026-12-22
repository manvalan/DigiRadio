// uses-cert: stamp-file GOLD D1E9-0A8B-2970-CE77
/// @file
/// Typed values of a measure of the tuner, FM or DAB.
#pragma once

#include <cstdint>

namespace radio {

/// Signal strength as the chip measures it.
// uses-cert: stamp GOLD E8E3-88BA-62EF-52B9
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
