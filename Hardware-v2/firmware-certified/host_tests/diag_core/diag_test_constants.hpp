// uses-cert: stamp-file GOLD 7947-883B-3ECD-0C27
/// @file
/// Values of the host tests of the peripheral checks, written by hand from
/// the sheet.
#pragma once

#include <array>
#include <cstdint>

#include "diag/diag_checks.hpp"

namespace diag_test {

/// Checks whose pass expires: all but analog_gate, the last one.
inline constexpr std::size_t kAgedCheckCount =
    diag::kPeripheralCheckCount - 1;

/// The longest a pass of each peripheral counts, in the order of the list;
/// the checks after these have no maximum age.
inline constexpr std::array<std::uint32_t, kAgedCheckCount>
    kSheetAgesMs = {3000,   3000, 180000, 180000, 180000,
                    3000,   3000, 3000,   180000};

/// Clock reading just after the wrap.
inline constexpr std::uint32_t kAfterWrapMs = 9;

/// Time from the last instant of the clock to kAfterWrapMs.
inline constexpr std::uint32_t kAcrossWrapAgeMs = 10;

/// Stability windows a check is left without running.
inline constexpr std::uint32_t kWindowsWaited = 3;

/// Rounds of a test where two tasks meet.
inline constexpr int kRaceRounds = 1000;

/// Errors of platform::PlatformError.
inline constexpr std::size_t kErrorCount = 8;

}  // namespace diag_test
