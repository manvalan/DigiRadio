// uses-cert: stamp-file GOLD 5DF9-0AB1-DF8D-FD45
/// @file
/// Limits and factory values of the crystal of the Si4684. This file holds
/// values only.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"

namespace radio {

/// Largest IBIAS of POWER_UP, in steps of 10 uA (AN649).
constexpr std::uint8_t kCrystalBiasMax = 127;

/// Largest CTUN of POWER_UP (AN649).
constexpr std::uint8_t kCrystalTrimMax = 63;

/// Nominal frequency of the crystal of the board.
constexpr core::Frequency<core::Hz> kCrystalNominal{19200000};

/// Widest departure from nominal that the chip accepts: 50 ppm
/// (datasheet Si4684, table 9).
constexpr core::Frequency<core::Hz> kCrystalSpread{960};

/// Bias of a board that was not calibrated (legacy v2
/// hardware_bootstrap.cpp).
constexpr std::uint8_t kDefaultCrystalBias = 72;

/// Trim of a board that was not calibrated (legacy v2
/// hardware_bootstrap.cpp).
constexpr std::uint8_t kDefaultCrystalTrim = 0;

}  // namespace radio
