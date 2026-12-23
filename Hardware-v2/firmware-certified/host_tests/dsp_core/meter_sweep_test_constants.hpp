// uses-cert: stamp-file GOLD A77A-5380-92B6-3555
/// @file
/// Times and counts of the meter sweep tests. Values only.
#pragma once

#include <chrono>
#include <cstddef>

namespace dsp::sweep_test {

/// The first instant someone asks for the meters.
constexpr std::chrono::milliseconds kAsked{100};
/// The meters and the bands of one sweep.
constexpr std::size_t kMeasured = 15;
/// Just short of a period.
constexpr std::chrono::milliseconds kNearlyAPeriod{999};
/// One millisecond.
constexpr std::chrono::milliseconds kTick{1};
/// What the header, the cell and the bits of one read add up to.
constexpr unsigned kBitsPerRead = 56;
/// Microseconds in a second.
constexpr double kMicrosPerSecond = 1e6;
/// Allowance for the driver around each transfer, in microseconds.
constexpr double kDriverMicrosPerRead = 40;

}  // namespace dsp::sweep_test
