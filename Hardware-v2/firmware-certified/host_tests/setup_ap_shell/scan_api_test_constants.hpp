// uses-cert: stamp-file GOLD 919C-1045-847D-D8F5
/// @file
/// Values of the tests of the non-blocking scan.
#pragma once

#include <cstddef>

#include "core/quantity.hpp"

namespace setup_ap_shell_test {

/// Time given to a scan.
constexpr core::Delay<core::ms> kScanLimit{200};
/// Waits after which the radio of the fake has finished.
constexpr std::size_t kPausesOfAScan = 3;
/// Waits that fill the time given to a scan.
constexpr std::size_t kPausesOfTheLimit = 4;

}  // namespace setup_ap_shell_test
