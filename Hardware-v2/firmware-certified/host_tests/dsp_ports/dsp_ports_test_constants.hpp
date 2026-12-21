// uses-cert: stamp-file GOLD DF33-4638-5880-EA53
/// @file
/// Values of the adapter tests, kept here so that the test sources hold no
/// number.
#pragma once

#include <cstddef>
#include <cstdint>

namespace dsp_ports::test {

/// Volumes of a profile: the one asked, another for the second channel and
/// one below the range of the chip.
constexpr double kAskedDb = -30.0;
constexpr double kOtherDb = -20.0;
constexpr double kTooLoudDb = 1.0;

/// Values that differ from the fixed equalizer and enhancements.
constexpr double kOtherGainDb = 3.0;
constexpr std::uint32_t kOtherCenterHz = 500;
constexpr double kOtherQ = 0.707;
constexpr std::uint8_t kSomeLevel = 40;

/// Reads of the profile made to show that none reaches the bus.
constexpr std::size_t kRepeatedReads = 100;

}  // namespace dsp_ports::test
