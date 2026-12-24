// uses-cert: stamp-file GOLD 5B66-1F59-7DB2-C656
/// @file
/// Values of the tests of the battery management (batteria/02-analisi-
/// piano.md). Values only, so that every number has one name.
#pragma once

#include <cstdint>

#include "core/point.hpp"
#include "core/quantity.hpp"

namespace power_test {

/// REG0B of no input: VBUS_STAT 000, the fixed bit set.
constexpr std::uint8_t kNoInputStatusByte = 0x02;
/// REG0B of a USB host: VBUS_STAT 001.
constexpr std::uint8_t kUsbHostStatusByte = 0x22;
/// REG0B of an adapter: VBUS_STAT 010.
constexpr std::uint8_t kAdapterStatusByte = 0x42;
/// REG0B of a code the datasheet does not name: VBUS_STAT 011.
constexpr std::uint8_t kUnnamedSourceStatusByte = 0x62;
/// REG0B of OTG: VBUS_STAT 111.
constexpr std::uint8_t kOtgStatusByte = 0xE2;
/// REG0E with THERM_STAT set and a BATV code.
constexpr std::uint8_t kThermalRegulationByte = 0x95;
/// REG0E with THERM_STAT clear and the same BATV code.
constexpr std::uint8_t kNoThermalRegulationByte = 0x15;
/// REG13 with VDPM_STAT alone.
constexpr std::uint8_t kVoltageDpmByte = 0x80;
/// REG13 with IDPM_STAT alone and an IDPM_LIM code.
constexpr std::uint8_t kCurrentDpmByte = 0x4A;
/// REG13 with both.
constexpr std::uint8_t kBothDpmByte = 0xC0;
/// REG13 with neither.
constexpr std::uint8_t kNoDpmByte = 0x0A;


/// A room-temperature die.
constexpr core::Temperature<core::degC> kWarmRoomDie{
    core::TemperatureInterval<core::degC>{25}};
/// One degree below the cold stop.
constexpr core::Temperature<core::degC> kBelowColdStop{
    core::TemperatureInterval<core::degC>{4}};
/// The cold stop itself: the rule stops only below it.
constexpr core::Temperature<core::degC> kAtColdStop{
    core::TemperatureInterval<core::degC>{5}};
/// Between the cold stop and the cold resume.
constexpr core::Temperature<core::degC> kInColdBand{
    core::TemperatureInterval<core::degC>{6}};
/// High in the cold band.
constexpr core::Temperature<core::degC> kHighInColdBand{
    core::TemperatureInterval<core::degC>{7}};
/// The cold resume itself: the rule resumes only above it.
constexpr core::Temperature<core::degC> kAtColdResume{
    core::TemperatureInterval<core::degC>{8}};
/// One degree above the cold resume.
constexpr core::Temperature<core::degC> kAboveColdResume{
    core::TemperatureInterval<core::degC>{9}};
/// The die of board 3 in a room of the house, held by the old rule.
constexpr core::Temperature<core::degC> kHouseDie{
    core::TemperatureInterval<core::degC>{15}};
/// One degree below the hot stop.
constexpr core::Temperature<core::degC> kBelowHotStop{
    core::TemperatureInterval<core::degC>{39}};
/// The hot stop itself: the rule stops only above it.
constexpr core::Temperature<core::degC> kAtHotStop{
    core::TemperatureInterval<core::degC>{40}};
/// One degree above the hot stop.
constexpr core::Temperature<core::degC> kAboveHotStop{
    core::TemperatureInterval<core::degC>{41}};
/// Between the hot resume and the hot stop.
constexpr core::Temperature<core::degC> kInHotBand{
    core::TemperatureInterval<core::degC>{38}};
/// The hot resume itself: the rule resumes only below it.
constexpr core::Temperature<core::degC> kAtHotResume{
    core::TemperatureInterval<core::degC>{35}};
/// One degree below the hot resume.
constexpr core::Temperature<core::degC> kBelowHotResume{
    core::TemperatureInterval<core::degC>{34}};
/// A die on a summer day, at the charge limit of the similar cell.
constexpr core::Temperature<core::degC> kSummerDie{
    core::TemperatureInterval<core::degC>{45}};
/// A die the former hot stop of 65 degrees still allowed.
constexpr core::Temperature<core::degC> kFormerlyAllowedHotDie{
    core::TemperatureInterval<core::degC>{60}};

/// CONFIG as the gauge starts: RCOMP 0x97, ATHD 4 %.
constexpr std::uint16_t kResetConfigWord = 0x971C;
/// CONFIG with the alert bit raised over the board word.
constexpr std::uint16_t kAlertedConfigWord = 0x9736;
/// The board CONFIG word the keeper writes.
constexpr std::uint16_t kExpectedConfigWord = 0x9716;
/// VALRT as the gauge starts: no voltage alert.
constexpr std::uint16_t kResetVoltageAlertWord = 0x00FF;
/// The board VALRT word: 3300 mV and 4300 mV.
constexpr std::uint16_t kExpectedVoltageAlertWord = 0xA5D7;
/// VRESET/ID as the gauge starts: 3.0 V, chip ID 0x5A.
constexpr std::uint16_t kResetResetWord = 0x965A;
/// VRESET/ID after the setup: 2.52 V, comparator off, ID kept.
constexpr std::uint16_t kExpectedResetWord = 0x7F5A;
/// STATUS with only the reset indicator.
constexpr std::uint16_t kResetIndicatorWord = 0x0100;
/// STATUS with the low-voltage and the 1 % change alerts.
constexpr std::uint16_t kAlertsWord = 0x2400;
/// CRATE of -16 steps, as two's complement.
constexpr std::uint16_t kFallingRateWord = 0xFFF0;
/// The rate that word holds.
constexpr std::int16_t kFallingRateSteps = -16;
/// SOC register at 50 %.
constexpr std::uint16_t kHalfCharge = 0x3200;
/// A rate of 20.8 %/h, in steps of 0.208 %/h.
constexpr std::int16_t kBriskRateSteps = 100;
/// A rate below the smallest one worth an estimate.
constexpr std::int16_t kTinyRateSteps = 2;
/// From 50 % to the 3 % cut at 20.8 %/h: 47 / 20.8 h, rounded down.
constexpr std::int64_t kHalfToEmptySeconds = 8134;
/// From 50 % to the 95 % stop at 20.8 %/h: 45 / 20.8 h, rounded down.
constexpr std::int64_t kHalfToFullSeconds = 7788;
/// SOC register at 95 %, the stop.
constexpr std::uint16_t kStopCharge = 0x5F00;
/// SOC register just below 95 %, one step under the stop.
constexpr std::uint16_t kBelowStopCharge = 0x5EFF;
/// SOC register at 90 %, the resume, still held.
constexpr std::uint16_t kResumeCharge = 0x5A00;
/// SOC register just below 90 %, one step under the resume.
constexpr std::uint16_t kBelowResumeCharge = 0x59FF;
/// What the app shows for 50 %: 50 * 100 / 95, rounded down.
constexpr std::int32_t kHalfShown = 52;
/// A cell voltage for levels built by hand.
constexpr core::Voltage<core::mV> kSomeCellVoltage{3800};

}  // namespace power_test
