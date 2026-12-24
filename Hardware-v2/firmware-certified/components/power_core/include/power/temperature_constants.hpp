// uses-cert: stamp-file GOLD 9DDE-DED7-5AE8-53E2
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

/// Die temperature above which the charge stops. The similar cell
/// USE-104060-3K charges between 0 and 45 degrees Celsius. The die sensor,
/// not calibrated, was measured about 5 degrees low (room at 17 degrees),
/// so the stop is 40 as read. Once the calibration is applied (step 2) the
/// limits become 45 and 40. In summer, with the radio on for long, the
/// charge may stop more often.
constexpr core::Temperature<core::degC> kChargeHotStop{
    core::TemperatureInterval<core::degC>{40}};

/// Die temperature below which a hot stop ends.
constexpr core::Temperature<core::degC> kChargeHotResume{
    core::TemperatureInterval<core::degC>{35}};

static_assert(kChargeColdStop < kChargeColdResume);
static_assert(kChargeColdResume < kChargeHotResume);
static_assert(kChargeHotResume < kChargeHotStop);

}  // namespace power
