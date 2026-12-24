// uses-cert: stamp-file GOLD FF6E-D280-7FB7-F51F
/// @file
/// Window of the charge on the die temperature of the ESP32
/// (batteria/02-analisi-piano.md, 2.f). Values only, so that every number
/// has one name.
#pragma once

#include "core/point.hpp"
#include "core/quantity.hpp"

namespace power {

/// Die temperature below which the charge stops: about 0-5 degrees Celsius
/// of air around a running radio.
constexpr core::Temperature<core::degC> kChargeColdStop{
    core::TemperatureInterval<core::degC>{15}};

/// Die temperature above which a cold stop ends.
constexpr core::Temperature<core::degC> kChargeColdResume{
    core::TemperatureInterval<core::degC>{18}};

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
