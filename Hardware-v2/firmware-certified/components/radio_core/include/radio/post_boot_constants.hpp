// uses-cert: stamp-file GOLD C2A2-A97E-381B-2CAC
/// @file
/// Settings the plan gives the running application. Source: legacy driver
/// Si4684Driver.cpp, configureAfterBoot (lines 572 to 733); the values are
/// not yet checked against a document page.
#pragma once

#include <cstdint>

#include "radio/fm_constants.hpp"
#include "core/quantity.hpp"
#include "radio/property_units.hpp"

namespace radio {

/// FM seek: the certified band (87.5 to 108.0 MHz) and 50 kHz steps, by
/// decision of the Architect. The legacy driver used 87.5 to 107.9 MHz
/// and 100 kHz.
constexpr KiloHertz kSeekBottom{kFmBandBottomKhz};
constexpr KiloHertz kSeekTop{kFmBandTopKhz};
constexpr KiloHertz kSeekStep{50};

/// Valid station thresholds (legacy lines 101 to 104; chip defaults are
/// 17 dBuV and 10 dB).
constexpr DbMicroVolt kValidRssiThreshold{5};
constexpr Decibel kValidSnrThreshold{3};

/// RDS groups before the interrupt (legacy line 672). With
/// FM_RDS_CONFIG (0x3C02, tolerances of blocks B and C/D at 2) these are
/// inside what AN649 p.113-114 allows (0x3C01: 0 to 25; 0x3C02: 0 to 2).
constexpr std::uint8_t kRdsFifoGroups = 1;

}  // namespace radio
