// uses-cert: stamp-file GOLD C34A-C09A-CF42-DCCF
/// @file
/// Register addresses, fields and safe values of the BQ25896 charger, from
/// TI datasheet SLUSC76. This file holds values only, so that every number
/// has one name.
#pragma once

#include <cstdint>

#include "core/ids.hpp"
#include "core/quantity.hpp"

namespace power {

/// The BQ25896 as the owner of its registers.
// uses-cert: stamp GOLD 7A81-F001-74EF-0E1C
struct Bq25896Chip {
    /// Width of a register address.
    using RegisterRep = std::uint8_t;
    /// Width of a register.
    using ValueRep = std::uint8_t;
};

/// Number of a BQ25896 register.
using ChargerRegister = core::RegisterAddress<Bq25896Chip>;

/// Content, field content or mask of a BQ25896 register.
using ChargerByte = core::RegisterValue<Bq25896Chip>;

// REG03, p.36: power-on configuration.

/// Address of REG03 (p.36).
constexpr ChargerRegister kRegPowerOnConfig{0x03};
/// Position of SYS_MIN[2:0] in REG03, bits 3..1 (p.36).
constexpr std::uint8_t kSysMinShift = 1;
/// Bits of SYS_MIN[2:0] in REG03 (p.36).
constexpr ChargerByte kSysMinMask{0x0E};
/// CHG_CONFIG bit of REG03: set, the charger charges (p.36).
constexpr ChargerByte kChargeEnableBit{0x10};
/// Bit of REG03 below SYS_MIN, to be left as it is (p.36).
constexpr ChargerByte kMinVbatMask{0x01};
/// Charge, boost, watchdog-reset and load bits of REG03 (p.36).
constexpr ChargerByte kChargeConfigMask{0xF0};
/// SYS_MIN voltage of code 0, (p.36).
constexpr core::Voltage<core::mV> kSysMinBase{3000};
/// SYS_MIN voltage of one code step, (p.36).
constexpr core::Voltage<core::mV> kSysMinStep{100};
/// Lowest system voltage the board is set to.
constexpr core::Voltage<core::mV> kSafeSysMin{3700};
/// SYS_MIN code of kSafeSysMin.
constexpr std::uint8_t kSafeSysMinCode = static_cast<std::uint8_t>(
    (kSafeSysMin - kSysMinBase).value() / kSysMinStep.value());

// REG04, p.37: fast charge current.

/// Address of REG04 (p.37).
constexpr ChargerRegister kRegChargeCurrent{0x04};
/// Bits of ICHG[6:0] in REG04; the field starts at bit 0 (p.37).
constexpr ChargerByte kIchgMask{0x7F};
/// EN_PUMPX bit of REG04, to be left as it is (p.37).
constexpr ChargerByte kEnPumpxMask{0x80};
/// Charge current of one ICHG step, (p.37).
constexpr core::Current<core::mA> kIchgStep{64};
/// Highest charge current the board allows.
constexpr core::Current<core::mA> kMaxCharge{1024};
/// ICHG code of kMaxCharge.
constexpr std::uint8_t kMaxChargeCode = static_cast<std::uint8_t>(
    kMaxCharge.value() / kIchgStep.value());

// REG07, p.40: charge timer and watchdog.

/// Address of REG07 (p.40).
constexpr ChargerRegister kRegTimerControl{0x07};
/// Position of WATCHDOG[1:0] in REG07, bits 5..4 (p.40).
constexpr std::uint8_t kWatchdogShift = 4;
/// Bits of WATCHDOG[1:0] in REG07 (p.40).
constexpr ChargerByte kWatchdogMask{0x30};
/// Termination and status-pin bits of REG07 (p.40).
constexpr ChargerByte kTermEnMask{0xC0};
/// Safety timer bits of REG07 (p.40).
constexpr ChargerByte kTimerFieldsMask{0x0F};
/// WATCHDOG code that disables the timer (p.40).
constexpr std::uint8_t kWatchdogDisabledCode = 0;

// REG0B, p.44: status.

/// Address of REG0B (p.44).
constexpr ChargerRegister kRegStatus{0x0B};
/// Position of CHRG_STAT[1:0] in REG0B, bits 4..3 (p.44).
constexpr std::uint8_t kChargeStatusShift = 3;
/// Bits of CHRG_STAT[1:0] in REG0B (p.44).
constexpr ChargerByte kChargeStatusMask{0x18};
/// Bit of REG0B that always reads 1 (p.44).
constexpr ChargerByte kStatusFixedOneBit{0x02};
/// PG_STAT bit of REG0B: the input source is good (p.44).
constexpr ChargerByte kPowerGoodBit{0x04};

// REG0C, p.45: faults. The first read returns the latched, earlier state.

/// Address of REG0C (p.45).
constexpr ChargerRegister kRegFault{0x0C};
/// WATCHDOG_FAULT bit of REG0C (p.45; see p.32 for its effect).
constexpr ChargerByte kWatchdogFaultBit{0x80};
/// BOOST_FAULT bit of REG0C (p.45).
constexpr ChargerByte kBoostFaultBit{0x40};
/// Position of CHRG_FAULT[1:0] in REG0C, bits 5..4 (p.45).
constexpr std::uint8_t kChargeFaultShift = 4;
/// CHRG_FAULT[1:0] bits of REG0C (p.45).
constexpr ChargerByte kChargeFaultMask{0x30};
/// BAT_FAULT bit of REG0C (p.45).
constexpr ChargerByte kBatteryFaultBit{0x08};
/// NTC_FAULT[2:0] bits of REG0C (p.45).
constexpr ChargerByte kNtcFaultMask{0x07};

// REG14, p.49: part information. Only ever read: bit 7 is REG_RST, which
// resets every register, the charge current and the charge enable too.

/// Address of REG14 (p.49).
constexpr ChargerRegister kRegPartInfo{0x14};
/// Position of PN[2:0] in REG14, bits 5..3 (p.49).
constexpr std::uint8_t kPartNumberShift = 3;
/// Bits of PN[2:0] in REG14 (p.49).
constexpr ChargerByte kPartNumberMask{0x38};

/// PN[2:0] of REG14: the part that answers at the charger's address.
enum class PartNumber : std::uint8_t {
    /// 000, the BQ25896. Every other code is another part.
    Bq25896 = 0,
};

}  // namespace power
