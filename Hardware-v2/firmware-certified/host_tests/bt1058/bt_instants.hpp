// uses-cert: stamp-file GOLD 5C4B-470B-6701-4666
/// @file
/// Instants of the BT1058 tests, from their count of milliseconds.
#pragma once

#include <cstdint>

#include "core/point.hpp"

namespace bt1058_test {

/// The instant that many milliseconds after the start of the board.
// uses-cert: stamp GOLD 0C7A-45F3-D488-411C
constexpr core::Instant<core::ms> at(std::int64_t ms) noexcept
{
    return core::Instant<core::ms>{core::Delay<core::ms>{ms}};
}

}  // namespace bt1058_test
