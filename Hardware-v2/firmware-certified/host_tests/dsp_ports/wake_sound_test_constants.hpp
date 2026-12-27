// uses-cert: stamp-file GOLD 2194-760B-9595-A0AA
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

}  // namespace dsp_ports::test
