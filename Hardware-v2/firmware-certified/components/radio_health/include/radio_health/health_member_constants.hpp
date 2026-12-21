// uses-cert: stamp-file GOLD 9878-E629-4889-E89A
/// @file
/// Names of the members and values of the "radio" object.
#pragma once

#include <array>
#include <string_view>

namespace radio_health {

/// Member that tells whether the analog side is powered.
constexpr char kAnalogField[] = "analog";

/// Member with the band of the last boot.
constexpr char kBandField[] = "band";

/// Member that tells whether the chip runs its firmware.
constexpr char kBootedField[] = "booted";

/// Member with the duration of the boot, in milliseconds.
constexpr char kBootMsField[] = "boot_ms";

/// Names of the bands, in the order of RadioBand.
constexpr auto kBandNames =
    std::to_array<std::string_view>({"none", "fm", "dab"});

}  // namespace radio_health
