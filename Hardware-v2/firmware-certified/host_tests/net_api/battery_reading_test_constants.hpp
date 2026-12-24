// uses-cert: stamp-file GOLD 4AB4-AFF2-15EC-FA47
/// @file
/// Every number of the tests of the battery reading has a name here.
#pragma once

#include <cstdint>

namespace api_test {

/// Raw SOC above a whole charge: 101.5 percent.
constexpr std::uint16_t kOverFullSoc = 25984;
/// Cell voltage the gauge gives, mV.
constexpr std::int32_t kCellMv = 3880;
/// BATV, mV.
constexpr std::int32_t kBatvMv = 3884;
/// SYSV, mV.
constexpr std::int32_t kSysvMv = 3904;
/// VBUSV on USB, mV.
constexpr std::int32_t kVbusvMv = 5000;
/// VBUSV of an empty input, the lowest code, mV.
constexpr std::int32_t kNoVbusvMv = 2600;
/// ICHGR while charging, mA.
constexpr std::int32_t kIchgrMa = 500;
/// REG0C with every fault and an NTC code of TS cold.
constexpr std::uint8_t kEveryFaultColdByte = 0xFD;
/// REG0C with an input fault and TS hot.
constexpr std::uint8_t kInputHotByte = 0x16;
/// REG0C with a thermal shutdown and TS warm.
constexpr std::uint8_t kThermalWarmByte = 0x22;
/// REG0C with TS cool.
constexpr std::uint8_t kCoolByte = 0x03;
/// REG0C with an NTC code the datasheet does not define.
constexpr std::uint8_t kUndefinedNtcByte = 0x07;

}  // namespace api_test
