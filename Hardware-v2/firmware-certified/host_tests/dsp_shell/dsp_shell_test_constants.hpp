// uses-cert: stamp-file GOLD 2F28-513C-BE61-A1D4
/// @file
/// Values the DSP shell tests use.
#pragma once

#include <cstdint>

namespace dsp_shell_test {

/// Tick of the board, 1000 Hz, and a coarse one of 100 Hz.
constexpr std::uint32_t kFastTickMs = 1;
constexpr std::uint32_t kSlowTickMs = 10;

/// A wait that spins, in ms and in us.
constexpr std::uint32_t kSpunMs = 1;
constexpr std::int64_t kSpunUs = 1000;

/// The longest wait that still spins.
constexpr std::int64_t kJustBelowUs = 1999;

/// The first wait that sleeps, and its ticks at 1000 Hz.
constexpr std::int64_t kFirstSleptUs = 2000;
constexpr std::uint32_t kFirstSleptTicks = 3;

/// The longer wait of the acceptance, and its ticks at 1000 and at 100 Hz.
constexpr std::uint32_t kSleptMs = 11;
constexpr std::uint32_t kSleptFastTicks = 12;
constexpr std::uint32_t kSleptSlowTicks = 3;

/// A wait that ends inside a millisecond, and its ticks at 1000 Hz.
constexpr std::int64_t kUnevenUs = 2001;
constexpr std::uint32_t kUnevenTicks = 4;

}  // namespace dsp_shell_test
