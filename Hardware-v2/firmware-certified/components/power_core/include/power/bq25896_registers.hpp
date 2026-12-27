// uses-cert: stamp-file GOLD 5A07-6D06-2930-B63D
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
// uses-cert: stamp GOLD 1D22-2960-CF69-3239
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

// REG02, p.35: ADC control.

/// Address of REG02 (p.35).
constexpr ChargerRegister kRegAdcControl{0x02};
/// CONV_START bit of REG02: written 1 it starts one conversion, and it
/// stays 1 during the conversion and the input source detection (p.35).
constexpr ChargerByte kConvStartBit{0x80};
/// CONV_RATE bit of REG02: set, the ADC converts every second (p.35).
constexpr ChargerByte kConvRateBit{0x40};
/// FORCE_DPDM bit of REG02: written 1 it forces a new detection of the
/// input source, and it clears itself once that is done (p.35).
constexpr ChargerByte kForceDpdmBit{0x02};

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

// REG06, p.39: charge voltage limit.

/// Address of REG06 (p.39).
constexpr ChargerRegister kRegChargeVoltage{0x06};
/// Position of VREG[5:0] in REG06, bits 7..2 (p.39).
constexpr std::uint8_t kChargeVoltageShift = 2;
/// Bits of VREG[5:0] in REG06; BATLOWV and VRECHG are below (p.39).
constexpr ChargerByte kChargeVoltageMask{0xFC};
/// VREG of code 0 (p.39).
constexpr core::Voltage<core::mV> kChargeVoltageBase{3840};
/// VREG of one code step (p.39).
constexpr core::Voltage<core::mV> kChargeVoltageStep{16};
/// VREG after a reset of the chip, code 23 (p.39).
constexpr core::Voltage<core::mV> kChargeVoltageFactory{4208};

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

// REG05, p.38: pre-charge and termination currents.
/// Address of REG05 (p.38).
constexpr ChargerRegister kRegChargeTermination{0x05};
/// Position of IPRECHG[3:0] in REG05, bits 7..4 (p.38).
constexpr std::uint8_t kPrechargeShift = 4;
/// Bits of IPRECHG[3:0] in REG05 (p.38).
constexpr ChargerByte kPrechargeMask{0xF0};
/// Bits of ITERM[3:0] in REG05; the field starts at bit 0 (p.38).
constexpr ChargerByte kTerminationMask{0x0F};
/// IPRECHG and ITERM of code 0 (p.38).
constexpr core::Current<core::mA> kTermCurrentBase{64};
/// IPRECHG and ITERM of one code step (p.38).
constexpr core::Current<core::mA> kTermCurrentStep{64};
// REG07, p.40: the safety timer fields.
/// EN_TIMER bit of REG07: set, the charge safety timer runs (p.40).
constexpr ChargerByte kTimerEnableBit{0x08};
/// Position of CHG_TIMER[1:0] in REG07, bits 2..1 (p.40).
constexpr std::uint8_t kChargeTimerShift = 1;
/// Bits of CHG_TIMER[1:0] in REG07 (p.40).
constexpr ChargerByte kChargeTimerMask{0x06};
/// CHG_TIMER code of 8 hours (p.40: 00 5 h, 01 8 h, 10 12 h, 11 20 h).
constexpr std::uint8_t kChargeTimer8hCode = 1;
// REG08, p.41: thermal regulation.
/// Address of REG08 (p.41).
constexpr ChargerRegister kRegThermalControl{0x08};
/// Bits of TREG[1:0] in REG08; the field starts at bit 0 (p.41).
constexpr ChargerByte kThermalLimitMask{0x03};
/// TREG code of 80 degrees Celsius (p.41: 00 60, 01 80, 10 100, 11 120).
constexpr std::uint8_t kThermalLimit80Code = 1;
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

/// Position of VBUS_STAT[2:0] in REG0B, bits 7..5 (p.44).
constexpr std::uint8_t kInputSourceShift = 5;
/// Bits of VBUS_STAT[2:0] in REG0B (p.44).
constexpr ChargerByte kInputSourceMask{0xE0};
/// VBUS_STAT code of no input (p.44).
constexpr std::uint8_t kInputNoneCode = 0;
/// VBUS_STAT code of a USB host, SDP (p.44).
constexpr std::uint8_t kInputUsbHostCode = 1;
/// VBUS_STAT code of an adapter, 3.25 A (p.44).
constexpr std::uint8_t kInputAdapterCode = 2;
/// VBUS_STAT code of OTG (p.44).
constexpr std::uint8_t kInputOtgCode = 7;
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

/// NTC_FAULT code of a normal temperature (p.45).
constexpr std::uint8_t kNtcNormalCode = 0;
/// NTC_FAULT code of TS warm, buck mode only (p.45).
constexpr std::uint8_t kNtcWarmCode = 2;
/// NTC_FAULT code of TS cool, buck mode only (p.45).
constexpr std::uint8_t kNtcCoolCode = 3;
/// NTC_FAULT code of TS cold, buck and boost mode (p.45).
constexpr std::uint8_t kNtcColdCode = 5;
/// NTC_FAULT code of TS hot, buck and boost mode (p.45).
constexpr std::uint8_t kNtcHotCode = 6;

// REG0E-REG12, p.46-48: results of the ADC.

/// Address of REG0E, BATV[6:0] below THERM_STAT (p.46).
constexpr ChargerRegister kRegBatteryAdc{0x0E};
/// THERM_STAT bit of REG0E: the chip is in thermal regulation (p.46).
constexpr ChargerByte kThermalRegulationBit{0x80};
/// Address of REG0F, SYSV[6:0] (p.47).
constexpr ChargerRegister kRegSystemAdc{0x0F};
/// Address of REG11, VBUSV[6:0] below VBUS_GD (p.48).
constexpr ChargerRegister kRegInputAdc{0x11};
/// Address of REG12, ICHGR[6:0] (p.48).
constexpr ChargerRegister kRegCurrentAdc{0x12};
/// Bits of the value of an ADC result; it starts at bit 0 (p.46-48).
constexpr ChargerByte kAdcCodeMask{0x7F};
/// VBUS_GD bit of REG11: VBUS is attached (p.48).
constexpr ChargerByte kVbusGoodBit{0x80};
/// BATV and SYSV of code 0 (p.46, p.47).
constexpr core::Voltage<core::mV> kAdcVoltageBase{2304};
/// BATV and SYSV of one code step (p.46, p.47).
constexpr core::Voltage<core::mV> kAdcVoltageStep{20};
/// VBUSV of code 0 (p.48).
constexpr core::Voltage<core::mV> kAdcInputBase{2600};
/// VBUSV of one code step (p.48).
constexpr core::Voltage<core::mV> kAdcInputStep{100};
/// ICHGR of one code step; code 0 is 0 mA (p.48).
constexpr core::Current<core::mA> kAdcCurrentStep{50};

// REG13, p.49: dynamic power management status.
/// Address of REG13 (p.49).
constexpr ChargerRegister kRegDpmStatus{0x13};
/// VDPM_STAT bit of REG13: the input voltage limit acts (p.49).
constexpr ChargerByte kVoltageDpmBit{0x80};
/// IDPM_STAT bit of REG13: the input current limit acts (p.49).
constexpr ChargerByte kCurrentDpmBit{0x40};
/// Bits of IDPM_LIM[5:0] in REG13: the input current limit in force (p.49).
constexpr ChargerByte kIdpmLimitMask{0x3F};
/// Current of IDPM_LIM code 0 (p.49).
constexpr core::Current<core::mA> kIdpmBase{100};
/// Current of one IDPM_LIM step (p.49).
constexpr core::Current<core::mA> kIdpmStep{50};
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

// REG09, p.43: the BATFET of the battery shutdown (ship-mode-batteria.md).

/// Address of REG09: FORCE_ICO, TMR2X_EN, BATFET_DIS, JEITA_VSET,
/// BATFET_DLY, BATFET_RST_EN and PUMPX (p.43).
constexpr ChargerRegister kRegBatfet{0x09};
/// BATFET_DIS bit of REG09: the BATFET turns off, cutting the battery
/// (p.43).
constexpr ChargerByte kBatfetDisableBit{0x20};
/// BATFET_DLY bit of REG09: BATFET_DIS acts after tSM_DLY (p.43).
constexpr ChargerByte kBatfetDelayBit{0x08};
/// The bits of REG09 the shutdown reads and writes.
constexpr ChargerByte kShipBitsMask{0x28};

}  // namespace power
