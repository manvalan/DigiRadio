// uses-cert: stamp-file GOLD 7002-D945-A74C-9E63
/// @file
/// Builds the instants of the tests from their distance to the boot.
#pragma once

#include "core/point.hpp"

namespace test_time {

/// The instant at this distance from the boot.
// uses-cert: stamp GOLD C3D0-5E10-E9CB-2903
constexpr core::Instant<core::ms> at(
    core::Delay<core::ms> sinceBoot) noexcept
{
    return core::Instant<core::ms>{sinceBoot};
}

}  // namespace test_time
