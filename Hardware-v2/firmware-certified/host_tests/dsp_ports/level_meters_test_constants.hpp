// uses-cert: stamp-file GOLD AF3B-C4F4-59C4-0B20
/// @file
/// Levels and times of the tests of the meter adapter. Values only.
#pragma once

#include <chrono>

#include "core/quantity.hpp"

namespace dsp_ports::meter_test {

/// When the sweep of the tests was taken.
constexpr std::chrono::milliseconds kTaken{5000};
/// One millisecond.
constexpr std::chrono::milliseconds kTick{1};
/// Tenths of a dBFS of the first meter; each next one is a step lower.
constexpr int kFirstTenths = -15;
constexpr int kStepTenths = -10;
/// Tenths of a dBFS of the first band.
constexpr int kFirstBandTenths = -305;
/// The dB of the radio, the output to Bluetooth, the line and the bands.
constexpr double kRadioLeftDb = -1.5;
constexpr double kRadioRightDb = -2.5;
constexpr double kBluetoothLeftDb = -3.5;
constexpr double kEsp32LeftDb = -5.5;
constexpr double kOutBluetoothLeftDb = -7.5;
constexpr double kOutLineRightDb = -10.5;
constexpr double kFirstBandDb = -30.5;
constexpr double kLastBandDb = -34.5;
/// Looks of the adapter while the task runs.
constexpr int kLooks = 2000;

}  // namespace dsp_ports::meter_test
