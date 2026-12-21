// uses-cert: stamp-file GOLD 7D16-E973-33F6-2541
/// @file
/// Values the radio shell tests use.
#pragma once

#include <cstddef>
#include <cstdint>

namespace radio_shell_test {

/// An uptime past the range of a 32-bit millisecond counter.
constexpr std::uint64_t kUptimePast32BitsMs = 5'000'000'000;

/// Microseconds that do not fill a millisecond.
constexpr std::uint64_t kPartialMilliMicros = 999;

/// Tick periods at 100 Hz and at 1000 Hz.
constexpr std::uint32_t kSlowTickMs = 10;
constexpr std::uint32_t kFastTickMs = 1;

/// The wait that the legacy firmware turned into no wait at 100 Hz.
constexpr std::uint32_t kShortWaitMs = 2;

/// A wait that ends inside a slow tick, and its length in slow ticks.
constexpr std::uint32_t kUnevenWaitMs = 25;
constexpr std::uint32_t kUnevenSlowTicks = 3;

/// A wait of a whole number of slow ticks, and that number.
constexpr std::uint32_t kEvenWaitMs = 20;
constexpr std::uint32_t kEvenSlowTicks = 2;

/// The longest wait, and its length in slow ticks.
constexpr std::uint32_t kLongestWaitMs = 4'294'967'295;
constexpr std::uint32_t kLongestSlowTicks = 429'496'730;

/// An offset inside the store, and a short read size.
constexpr std::size_t kSampleOffset = 4096;
constexpr std::size_t kSampleSize = 16;

}  // namespace radio_shell_test
