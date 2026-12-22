// uses-cert: stamp-file GOLD C040-4A28-A738-3578
/// @file
/// Register addresses, fields and safe values of the BQ25896 charger, from
/// TI datasheet SLUSC76. This file holds values only, so that every number
/// has one name.
#pragma once

#include <cstdint>

namespace power {

// REG03, p.36: power-on configuration.

/// Address of REG03 (p.36).
constexpr std::uint8_t kRegPowerOnConfig = 0x03;
/// Position of SYS_MIN[2:0] in REG03, bits 3..1 (p.36).
constexpr std::uint8_t kSysMinShift = 1;
/// Bits of SYS_MIN[2:0] in REG03 (p.36).
constexpr std::uint8_t kSysMinMask = 0x0E;
/// CHG_CONFIG bit of REG03: set, the charger charges (p.36).
constexpr std::uint8_t kChargeEnableBit = 0x10;
/// Bit of REG03 below SYS_MIN, to be left as it is (p.36).
constexpr std::uint8_t kMinVbatMask = 0x01;
/// Charge, boost, watchdog-reset and load bits of REG03 (p.36).
constexpr std::uint8_t kChargeConfigMask = 0xF0;
/// SYS_MIN voltage of code 0, in mV (p.36).
constexpr std::uint32_t kSysMinBaseMv = 3000;
/// SYS_MIN voltage of one code step, in mV (p.36).
constexpr std::uint32_t kSysMinStepMv = 100;
/// Lowest system voltage the board is set to, in mV.
constexpr std::uint32_t kSafeSysMinMv = 3700;
/// SYS_MIN code of kSafeSysMinMv.
constexpr std::uint8_t kSafeSysMinCode =
    (kSafeSysMinMv - kSysMinBaseMv) / kSysMinStepMv;

// REG04, p.37: fast charge current.

/// Address of REG04 (p.37).
constexpr std::uint8_t kRegChargeCurrent = 0x04;
/// Bits of ICHG[6:0] in REG04; the field starts at bit 0 (p.37).
constexpr std::uint8_t kIchgMask = 0x7F;
/// EN_PUMPX bit of REG04, to be left as it is (p.37).
constexpr std::uint8_t kEnPumpxMask = 0x80;
/// Charge current of one ICHG step, in mA (p.37).
constexpr std::uint32_t kIchgStepMa = 64;
/// Highest charge current the board allows, in mA.
constexpr std::uint32_t kMaxChargeMa = 1024;
/// ICHG code of kMaxChargeMa.
constexpr std::uint8_t kMaxChargeCode = kMaxChargeMa / kIchgStepMa;

// REG07, p.40: charge timer and watchdog.

/// Address of REG07 (p.40).
constexpr std::uint8_t kRegTimerControl = 0x07;
/// Position of WATCHDOG[1:0] in REG07, bits 5..4 (p.40).
constexpr std::uint8_t kWatchdogShift = 4;
/// Bits of WATCHDOG[1:0] in REG07 (p.40).
constexpr std::uint8_t kWatchdogMask = 0x30;
/// Termination and status-pin bits of REG07 (p.40).
constexpr std::uint8_t kTermEnMask = 0xC0;
/// Safety timer bits of REG07 (p.40).
constexpr std::uint8_t kTimerFieldsMask = 0x0F;
/// WATCHDOG code that disables the timer (p.40).
constexpr std::uint8_t kWatchdogDisabledCode = 0;

// REG0B, p.44: status.

/// Address of REG0B (p.44).
constexpr std::uint8_t kRegStatus = 0x0B;
/// Position of CHRG_STAT[1:0] in REG0B, bits 4..3 (p.44).
constexpr std::uint8_t kChargeStatusShift = 3;
/// Bits of CHRG_STAT[1:0] in REG0B (p.44).
constexpr std::uint8_t kChargeStatusMask = 0x18;
/// PG_STAT bit of REG0B: the input source is good (p.44).
constexpr std::uint8_t kPowerGoodBit = 0x04;

// REG0C, p.45: faults. The first read returns the latched, earlier state.

/// Address of REG0C (p.45).
constexpr std::uint8_t kRegFault = 0x0C;
/// WATCHDOG_FAULT bit of REG0C (p.45; see p.32 for its effect).
constexpr std::uint8_t kWatchdogFaultBit = 0x80;
/// BOOST_FAULT bit of REG0C (p.45).
constexpr std::uint8_t kBoostFaultBit = 0x40;
/// CHRG_FAULT[1:0] bits of REG0C (p.45).
constexpr std::uint8_t kChargeFaultMask = 0x30;
/// BAT_FAULT bit of REG0C (p.45).
constexpr std::uint8_t kBatteryFaultBit = 0x08;
/// NTC_FAULT[2:0] bits of REG0C (p.45).
constexpr std::uint8_t kNtcFaultMask = 0x07;

}  // namespace power
