// uses-cert: stamp-file GOLD BD3E-7963-9B47-A28F
/// @file
/// Cells, gauge registers and times of the low battery tests. Values only.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"
#include "power/low_battery_tracker.hpp"

namespace power_test {

/// One second of the rig.
constexpr core::Delay<core::ms> kOneSecond{1000};
/// Seconds that do not yet complete a debounce.
constexpr int kSecondsShort = 29;
/// Seconds ticked before the one that completes a debounce.
constexpr int kSecondsBefore = 30;
/// Seconds well beyond a debounce.
constexpr int kSecondsLong = 90;

/// A healthy cell.
constexpr power::BatterySample kFull{
    core::Ratio<core::percent>{50}, core::Voltage<core::mV>{3700}};
/// Voltage just under the warning.
constexpr power::BatterySample kLowVoltage{
    core::Ratio<core::percent>{50}, core::Voltage<core::mV>{3399}};
/// Voltage exactly at the warning: not low.
constexpr power::BatterySample kAtWarnVoltage{
    core::Ratio<core::percent>{50}, core::Voltage<core::mV>{3400}};
/// Charge exactly at the warning: low.
constexpr power::BatterySample kLowCharge{
    core::Ratio<core::percent>{10}, core::Voltage<core::mV>{3700}};
/// Voltage just under the cut.
constexpr power::BatterySample kCutVoltage{
    core::Ratio<core::percent>{50}, core::Voltage<core::mV>{3299}};
/// Charge exactly at the cut.
constexpr power::BatterySample kCutCharge{
    core::Ratio<core::percent>{3}, core::Voltage<core::mV>{3700}};
/// Above both warnings, inside the hysteresis of the voltage.
constexpr power::BatterySample kInsideVoltageMargin{
    core::Ratio<core::percent>{50}, core::Voltage<core::mV>{3449}};
/// Above both warnings, inside the hysteresis of the charge.
constexpr power::BatterySample kInsideChargeMargin{
    core::Ratio<core::percent>{12}, core::Voltage<core::mV>{3700}};
/// The least that clears the warning.
constexpr power::BatterySample kClearing{
    core::Ratio<core::percent>{13}, core::Voltage<core::mV>{3450}};

/// The two bytes of a gauge register.
// uses-cert: stamp GOLD 05BA-CE07-A4C2-7677
struct GaugeWord {
    /// First byte on the bus.
    std::uint8_t high;
    /// Second byte on the bus.
    std::uint8_t low;
};

/// VCELL of 3700 mV.
constexpr GaugeWord kVcellHealthy{0xB9, 0x00};
/// VCELL of 3350 mV: low, not critical.
constexpr GaugeWord kVcellLow{0xA7, 0x80};
/// VCELL of 3200 mV: critical.
constexpr GaugeWord kVcellCritical{0xA0, 0x00};
/// SOC of 50 percent.
constexpr GaugeWord kSocHealthy{0x32, 0x00};
/// SOC of 3 percent.
constexpr GaugeWord kSocCritical{0x03, 0x00};

}  // namespace power_test
