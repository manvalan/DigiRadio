// uses-cert: stamp-file GOLD 7E91-164C-998E-0857
/// @file
/// Constants used only by the host tests of the boot core.
#pragma once

#include <cstdint>

namespace boot_test {

/// Two-minute window of the earlier firmware. The product raises any window
/// below the approved minimum, so tests use it to prove that the raise holds.
constexpr std::uint32_t kLegacyStabilityWindowMs = 120000;

}  // namespace boot_test
