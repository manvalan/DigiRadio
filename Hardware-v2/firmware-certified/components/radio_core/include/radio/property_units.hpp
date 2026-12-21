// uses-cert: stamp-file GOLD 14AB-550E-DE71-7C09
/// @file
/// Quantities the property values are made of. They stay local to the
/// radio code until the core component offers common unit types.
#pragma once

#include <cstdint>

namespace radio {

/// A frequency in Hz.
// uses-cert: stamp GOLD 1F2D-62AD-6CEC-B723
struct Hertz {
    /// Number of Hz.
    std::uint32_t count;
};

/// A frequency in kHz.
// uses-cert: stamp GOLD E460-734F-7168-C457
struct KiloHertz {
    /// Number of kHz.
    std::uint32_t count;
};

/// An RF input level in dBuV.
// uses-cert: stamp GOLD 16FF-19E6-3F61-CEBB
struct DbMicroVolt {
    /// Number of dBuV.
    std::uint8_t count;
};

/// A ratio in dB.
// uses-cert: stamp GOLD 1C0A-8D21-B557-8B35
struct Decibel {
    /// Number of dB.
    std::uint8_t count;
};

}  // namespace radio
