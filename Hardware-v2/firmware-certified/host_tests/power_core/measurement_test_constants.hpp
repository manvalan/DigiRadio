// uses-cert: stamp-file GOLD CE42-56E1-32D1-3B64
/// @file
/// Values of the tests of the ADC of the BQ25896 and of its readings.
/// Every number of those tests has a name here.
#pragma once

#include <cstdint>

namespace power_test {

/// REG02 after reset: ICO_EN and AUTO_DPDM_EN.
constexpr std::uint8_t kAdcControlResetByte = 0x11;
/// REG02 after reset with CONV_START set.
constexpr std::uint8_t kAdcControlStartedByte = 0x91;
/// REG02 with a continuous conversion left on and every other bit set.
constexpr std::uint8_t kAdcControlContinuousByte = 0x7F;
/// The same after a single conversion was asked: CONV_RATE cleared, and
/// FORCE_DPDM too, so that no new detection of the input is forced.
constexpr std::uint8_t kAdcControlSingleByte = 0xBD;
/// CONV_START of REG02, which the chip clears when a conversion ends.
constexpr std::uint8_t kAdcControlConvStartMask = 0x80;
/// AUTO_DPDM_EN of REG02, one of the bits a start must keep.
constexpr std::uint8_t kAdcControlKeptMask = 0x01;

/// The lowest code of an ADC field.
constexpr std::uint8_t kCodeZero = 0x00;
/// The next one.
constexpr std::uint8_t kCodeOne = 0x01;
/// The highest one.
constexpr std::uint8_t kCodeMax = 0x7F;
/// The highest code with bit 7, which is not part of the value, set.
constexpr std::uint8_t kCodeMaxAndFlag = 0xFF;

/// BATV and SYSV at code 0, mV.
constexpr std::int32_t kVoltageAtZeroMv = 2304;
/// At code 1.
constexpr std::int32_t kVoltageAtOneMv = 2324;
/// At the highest code.
constexpr std::int32_t kVoltageAtMaxMv = 4844;
/// VBUSV at code 0, mV.
constexpr std::int32_t kInputAtZeroMv = 2600;
/// At code 1.
constexpr std::int32_t kInputAtOneMv = 2700;
/// At the highest code.
constexpr std::int32_t kInputAtMaxMv = 15300;
/// ICHGR at code 1, mA.
constexpr std::int32_t kCurrentAtOneMa = 50;
/// At the highest code.
constexpr std::int32_t kCurrentAtMaxMa = 6350;

/// BATV code of the battery of board 3, with THERM_STAT clear.
constexpr std::uint8_t kBoardBatteryCode = 79;
/// The voltage of that code.
constexpr std::int32_t kBoardBatteryMv = 3884;
/// SYSV code of the same board.
constexpr std::uint8_t kBoardSystemCode = 80;
/// The voltage of that code.
constexpr std::int32_t kBoardSystemMv = 3904;
/// REG11 with VBUS_GD and a 5 V code.
constexpr std::uint8_t kUsbInputByte = 0x98;
/// The voltage of that byte.
constexpr std::int32_t kUsbInputMv = 5000;
/// ICHGR code while charging on USB.
constexpr std::uint8_t kUsbChargeCode = 10;
/// The current of that code.
constexpr std::int32_t kUsbChargeMa = 500;
/// REG0B on a good input that is fast charging.
constexpr std::uint8_t kStatusFastChargeByte = 0x56;
/// Gauge VCELL high byte of a cell at 3.6 V, below SYS_MIN.
constexpr std::uint8_t kLowVcellHighByte = 0xB4;
/// Its low byte.
constexpr std::uint8_t kLowVcellLowByte = 0x00;
/// Gauge VCELL high byte of a cell at SYS_MIN and just above it.
constexpr std::uint8_t kSysMinVcellHighByte = 0xB9;
/// Low byte of a cell at exactly 3.7 V.
constexpr std::uint8_t kSysMinVcellLowByte = 0x00;
/// The voltage of those bytes, SYS_MIN.
constexpr std::int32_t kSysMinCellMv = 3700;
/// Low byte of the first VCELL value that reads above 3700 mV.
constexpr std::uint8_t kAboveSysMinVcellLowByte = 0x0D;
/// The voltage of that value, in whole millivolts.
constexpr std::int32_t kAboveSysMinCellMv = 3701;

}  // namespace power_test
