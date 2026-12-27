// uses-cert: stamp-file GOLD 62BB-31BE-5039-946C
/// @file
/// Values of the tests of the sound view of the alarm, kept here so that the
/// test sources hold no number.
#pragma once

#include "core/quantity.hpp"
#include "core/units.hpp"

namespace dsp_ports::test {

/// A volume the chip reads, in dB, and the same in tenths of a dB.
constexpr double kReadDb = -30.04;
constexpr core::Level<core::ddB> kReadTenths{-300};

/// A reading just above -45 dB: rounded, not cut, it is -45.0 dB.
constexpr double kNearAlarmDb = -44.96;

/// That reading in tenths of a dB, rounded to the nearest.
constexpr core::Level<core::ddB> kNearAlarmTenths{-450};

}  // namespace dsp_ports::test
