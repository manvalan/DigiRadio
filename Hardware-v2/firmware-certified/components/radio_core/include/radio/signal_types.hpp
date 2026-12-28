// uses-cert: stamp-file GOLD FDFB-0FE4-63A9-C43F
/// @file
/// Typed values of a measure of the tuner, FM or DAB.
#pragma once

#include <cstdint>

namespace radio {

/// RSSI of TEST_GET_RSSI: signed 8.8, in 1/256 dBuV.
// uses-cert: stamp GOLD C21C-DCD4-6C77-E930
struct FineRssi {
    /// The value, 256 to one dBuV.
    std::int16_t q8;

    /// Same value.
    [[nodiscard]] constexpr bool operator==(const FineRssi&) const noexcept =
        default;
};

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
