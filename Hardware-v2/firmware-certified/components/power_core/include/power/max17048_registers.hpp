// uses-cert: stamp-file GOLD 125E-4BCC-9B76-E900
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
// uses-cert: stamp GOLD 80BF-6B2D-8D18-9446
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
/// Address of HIBRT: HibThr in the high byte, ActThr in the low byte.
constexpr GaugeRegister kRegHibernate{0x0A};

/// Address of CONFIG: RCOMP, SLEEP, ALSC, ALRT and ATHD (p.11-12).
constexpr GaugeRegister kRegConfig{0x0C};
/// Address of VALRT: MIN in the high byte, MAX in the low byte (p.13).
constexpr GaugeRegister kRegVoltageAlert{0x14};
/// Address of CRATE, the signed rate of charge (p.11).
constexpr GaugeRegister kRegChargeRate{0x16};
/// Address of VRESET/ID: VRESET and Dis in the high byte (p.13).
constexpr GaugeRegister kRegReset{0x18};
/// Address of STATUS: the alert flags in the high byte (p.14).
constexpr GaugeRegister kRegGaugeStatus{0x1A};
/// ALRT bit of CONFIG: an alert is pending; software writes it 0 (p.10, 12).
constexpr GaugeWord kConfigAlertBit{0x0020};
/// RI bit of STATUS: the chip was reset and is not configured (p.14).
constexpr GaugeWord kStatusResetBit{0x0100};
/// VH, VL, VR, HD and SC bits of STATUS, bits 13..9 (p.14).
constexpr GaugeWord kStatusAlertMask{0x3E00};
/// VH bit of STATUS: VCELL above VALRT.MAX (p.14).
constexpr GaugeWord kStatusHighBit{0x0200};
/// VL bit of STATUS: VCELL below VALRT.MIN (p.14).
constexpr GaugeWord kStatusLowBit{0x0400};
/// VR bit of STATUS: voltage reset (p.14).
constexpr GaugeWord kStatusVoltageResetBit{0x0800};
/// HD bit of STATUS: SOC crossed ATHD (p.14).
constexpr GaugeWord kStatusLowChargeBit{0x1000};
/// SC bit of STATUS: SOC changed by 1 % (p.14).
constexpr GaugeWord kStatusChangeBit{0x2000};
/// Bits of the high byte of VRESET/ID, which the board writes (p.13).
constexpr GaugeWord kResetWritableMask{0xFF00};
/// Weight of one CRATE step, 0.208 %/h, in thousandths of a percent per
/// hour (p.11).
constexpr std::int32_t kRateStepMilliPercentPerHour = 208;

/// Weight of one VALRT step, in mV (p.13).
constexpr std::int32_t kVoltageAlertStepMv = 20;

/// Bytes of one register.
constexpr std::size_t kGaugeWordBytes = 2;
/// Bits of the low byte of a register.
constexpr std::uint16_t kGaugeLowByteMask = 0x00FF;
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

}  // namespace power
