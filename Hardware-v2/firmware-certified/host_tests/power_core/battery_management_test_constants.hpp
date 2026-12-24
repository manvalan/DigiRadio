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
    core::TemperatureInterval<core::degC>{40}};
/// One degree below the cold stop.
constexpr core::Temperature<core::degC> kBelowColdStop{
    core::TemperatureInterval<core::degC>{14}};
/// Between the cold stop and the cold resume.
constexpr core::Temperature<core::degC> kInColdBand{
    core::TemperatureInterval<core::degC>{17}};
/// One degree above the cold resume.
constexpr core::Temperature<core::degC> kAboveColdResume{
    core::TemperatureInterval<core::degC>{19}};
/// One degree above the hot stop.
constexpr core::Temperature<core::degC> kAboveHotStop{
    core::TemperatureInterval<core::degC>{66}};
/// Between the hot resume and the hot stop.
constexpr core::Temperature<core::degC> kInHotBand{
    core::TemperatureInterval<core::degC>{62}};
/// One degree below the hot resume.
constexpr core::Temperature<core::degC> kBelowHotResume{
    core::TemperatureInterval<core::degC>{59}};

}  // namespace power_test
