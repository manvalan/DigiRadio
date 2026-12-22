// uses-cert: stamp-file GOLD 6E9B-A454-7F5F-FE83
/// @file
/// Quantities the property values are made of, as the core types. dBuV
/// stays local until the core has that unit.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"

namespace radio {

/// A frequency in hertz.
using Hertz = core::Frequency<core::Hz>;

/// A frequency in kilohertz.
using KiloHertz = core::Frequency<core::kHz>;

/// A level in decibels.
using Decibel = core::Level<core::dB>;

/// An RF input level in dBuV.
// uses-cert: stamp GOLD 16FF-19E6-3F61-CEBB
struct DbMicroVolt {
    /// Number of dBuV.
    std::uint8_t count;
};

}  // namespace radio
