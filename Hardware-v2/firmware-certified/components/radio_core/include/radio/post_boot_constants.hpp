// uses-cert: stamp-file GOLD C1FF-BA08-73AB-6DD1
/// @file
/// Settings the plan gives the running application. Source: legacy driver
/// Si4684Driver.cpp, configureAfterBoot (lines 572 to 733). Page numbers are
/// those of AN649 Rev. 2.0, as quoted by the research notes.
#pragma once

#include <cstdint>

#include "radio/fm_constants.hpp"
#include "core/quantity.hpp"
#include "radio/property_units.hpp"

namespace radio {

/// FM seek: the certified band (87.5 to 108.0 MHz) and 50 kHz steps, by
/// decision of the Architect. The legacy driver used 87.5 to 107.9 MHz
/// and 100 kHz. Band limits: AN649 p. 85; the
/// accepted spacings are not in the research notes.
constexpr KiloHertz kSeekBottom{kFmBandBottomKhz};
constexpr KiloHertz kSeekTop{kFmBandTopKhz};
constexpr KiloHertz kSeekStep{50};

/// Valid station thresholds: the chip defaults (fm_constants.hpp), not
/// the legacy 5 dBuV and 3 dB (legacy lines 101 to 104).
constexpr DbMicroVolt kValidRssiThreshold{kFmSeekRssiDbuv};
constexpr Decibel kValidSnrThreshold{kFmSeekSnrDb};

/// RDS groups before the interrupt (legacy line 672). With
/// FM_RDS_CONFIG (0x3C02, tolerances of blocks B and C/D at 2) these are
/// inside what AN649 p.113-114 allows (0x3C01: 0 to 25; 0x3C02: 0 to 2).
constexpr std::uint8_t kRdsFifoGroups = 1;

}  // namespace radio
