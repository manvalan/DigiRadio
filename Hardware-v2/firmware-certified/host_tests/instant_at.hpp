// uses-cert: stamp-file GOLD 02CA-60EA-A8B2-F9B5
/// @file
/// Builds the instants of the tests from their distance to the boot.
#pragma once

#include "core/point.hpp"

namespace test_time {

/// The instant at this distance from the boot.
// uses-cert: stamp GOLD 68AC-42CF-1F00-01A6
constexpr core::Instant<core::ms> at(
    core::Delay<core::ms> sinceBoot) noexcept
{
    return core::Instant<core::ms>{sinceBoot};
}

}  // namespace test_time
