// uses-cert: stamp-file GOLD A60D-9DD3-65CD-4648
/// @file
/// Values of the host tests of the peripheral checks, written by hand from
/// the sheet.
#pragma once

#include <array>
#include <cstdint>

#include "diag/diag_checks.hpp"

namespace diag_test {

/// The longest a pass of each check counts, in the order of the list.
inline constexpr std::array<std::uint32_t, diag::kPeripheralCheckCount>
    kSheetAgesMs = {3000,   3000, 180000, 180000, 180000,
                    3000,   3000, 3000,   180000};

/// Clock reading just after the wrap.
inline constexpr std::uint32_t kAfterWrapMs = 9;

/// Time from the last instant of the clock to kAfterWrapMs.
inline constexpr std::uint32_t kAcrossWrapAgeMs = 10;

/// Stability windows a check is left without running.
inline constexpr std::uint32_t kWindowsWaited = 3;

}  // namespace diag_test
