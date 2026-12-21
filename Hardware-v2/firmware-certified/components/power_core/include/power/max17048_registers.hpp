// uses-cert: stamp-file GOLD 05A0-8CC8-18C2-7172
/// @file
/// Registers and scales of the MAX17048 fuel gauge, from the Analog Devices
/// MAX17048/MAX17049 datasheet. This file holds values only, so that every
/// number has one name. Registers are 16 bits, high byte first.
#pragma once

#include <cstddef>
#include <cstdint>

namespace power {

/// Address of VCELL, the cell voltage (p.10).
constexpr std::uint8_t kRegVcell = 0x02;
/// Address of SOC, the state of charge (p.10).
constexpr std::uint8_t kRegSoc = 0x04;
/// Address of VERSION, the production version (p.10-11).
constexpr std::uint8_t kRegVersion = 0x08;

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
constexpr std::uint16_t kVersionFamilyMask = 0xFFF0;
/// Family bits of a MAX17048: VERSION reads 0x001x (p.10-11).
constexpr std::uint16_t kVersionFamily = 0x0010;

}  // namespace power
