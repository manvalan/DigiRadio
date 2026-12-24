// uses-cert: stamp-file GOLD 217A-6155-2428-120E
/// @file
/// Window of the charge on the die temperature of the ESP32
/// (batteria/02-analisi-piano.md, 2.f). Values only, so that every number
/// has one name.
#pragma once

#include "core/point.hpp"
#include "core/quantity.hpp"

namespace power {

/// Die temperature below which the charge stops. TI SLYT365 (JEITA) and
/// Battery University BU-410 forbid charging below 0 degrees Celsius; the
/// 0-10 band allows 0.5C and our charge is at most 0.34C. This die rule is
/// a coarse guard until the sensor is measured: the real cold protection of
/// the cell is its PCM and the low current.
constexpr core::Temperature<core::degC> kChargeColdStop{
    core::TemperatureInterval<core::degC>{5}};

/// Die temperature above which a cold stop ends.
constexpr core::Temperature<core::degC> kChargeColdResume{
    core::TemperatureInterval<core::degC>{8}};

/// Die temperature above which the charge stops.
constexpr core::Temperature<core::degC> kChargeHotStop{
    core::TemperatureInterval<core::degC>{65}};

/// Die temperature below which a hot stop ends.
constexpr core::Temperature<core::degC> kChargeHotResume{
    core::TemperatureInterval<core::degC>{60}};

static_assert(kChargeColdStop < kChargeColdResume);
static_assert(kChargeColdResume < kChargeHotResume);
static_assert(kChargeHotResume < kChargeHotStop);

}  // namespace power
