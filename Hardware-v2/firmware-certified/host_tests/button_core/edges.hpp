// uses-cert: stamp-file GOLD 399C-623E-2DE6-DEE7
/// @file
/// Edges written by the tests, in milliseconds since the boot.
#pragma once

#include <array>
#include <cstdint>

#include "button/button_types.hpp"
#include "button/edge_ring.hpp"
#include "button_test_constants.hpp"

namespace button_test {

/// The instant this many ms after the boot, in microseconds.
// uses-cert: stamp GOLD 246D-3380-9B01-6122
inline core::Instant<core::us> atMs(std::int64_t ms) noexcept
{
    return core::Instant<core::us>{core::Delay<core::us>{ms * kUsPerMs}};
}

/// The pin going down at that time.
// uses-cert: stamp GOLD 0A5C-A3E2-DB01-D13D
inline button::Edge down(std::int64_t ms) noexcept
{
    return {atMs(ms), boot::ButtonLevel::Pressed};
}

/// The pin going up at that time.
// uses-cert: stamp GOLD 0D05-1C69-EE90-6436
inline button::Edge up(std::int64_t ms) noexcept
{
    return {atMs(ms), boot::ButtonLevel::Released};
}

/// The interrupt of the thread tests: kRaceEdges edges, each later than the
/// one before.
// uses-cert: stamp GOLD 2014-6FBA-5F9F-AB16
inline void writeIncreasing(button::EdgeRing& ring) noexcept
{
    for (std::int64_t at = 1; at <= kRaceEdges; ++at) {
        ring.push(at, boot::ButtonLevel::Pressed);
    }
}

}  // namespace button_test
