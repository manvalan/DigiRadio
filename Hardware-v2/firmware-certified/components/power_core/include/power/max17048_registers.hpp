// uses-cert: stamp-file GOLD F742-62BB-AB62-247A
/// @file
/// Registers and scales of the MAX17048 fuel gauge, from the Analog Devices
/// MAX17048/MAX17049 datasheet. This file holds values only, so that every
/// number has one name. Registers are 16 bits, high byte first.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/ids.hpp"

namespace power {

/// The MAX17048 as the owner of its registers.
// uses-cert: stamp GOLD 704F-2F34-2DF2-B9A0
struct Max17048Chip {
    /// Width of a register address.
    using RegisterRep = std::uint8_t;
    /// Width of a register.
    using ValueRep = std::uint16_t;
};

/// Number of a MAX17048 register.
using GaugeRegister = core::RegisterAddress<Max17048Chip>;

/// Content, or mask, of a MAX17048 register.
using GaugeWord = core::RegisterValue<Max17048Chip>;

/// Address of VCELL, the cell voltage (p.10).
constexpr GaugeRegister kRegVcell{0x02};
/// Address of SOC, the state of charge (p.10).
constexpr GaugeRegister kRegSoc{0x04};
/// Address of VERSION, the production version (p.10-11).
constexpr GaugeRegister kRegVersion{0x08};

/// Bytes of one register.
constexpr std::size_t kGaugeWordBytes = 2;
/// Bits that the high byte stands above the low byte.
constexpr std::uint8_t kGaugeHighByteShift = 8;

/// Weight of one VCELL step, 78.125 uV, in nV (p.10).
constexpr std::uint64_t kVcellStepNv = 78125;
/// Nanovolts in one millivolt.
constexpr std::uint64_t kNvPerMv = 1000000;

/// Bits of VERSION that name the family; the low four are the revision
/// (p.10-11).
constexpr GaugeWord kVersionFamilyMask{0xFFF0};
/// Family bits of a MAX17048: VERSION reads 0x001x (p.10-11).
constexpr GaugeWord kVersionFamily{0x0010};

/// Steps of the SOC register in one percent (p.10).
constexpr std::uint16_t kSocStepsPerPercent = 256;

}  // namespace power
