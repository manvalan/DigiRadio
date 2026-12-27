// uses-cert: stamp-file GOLD 5F20-685F-E63A-BB45
/// @file
/// The instant of a poll of the power monitor, from the milliseconds the
/// tests of the power chapter count in.
#pragma once

#include <cstdint>

#include "../instant_at.hpp"

namespace power_test {

/// The instant at that many milliseconds from the boot.
// uses-cert: stamp GOLD 0DA6-CF23-8D16-F81B
[[nodiscard]] constexpr core::Instant<core::ms> at(std::uint32_t ms) noexcept
{
    return test_time::at(core::Delay<core::ms>{ms});
}

}  // namespace power_test
