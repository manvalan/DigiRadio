// uses-cert: stamp-file GOLD FA10-66DA-3633-3338
/// @file
/// Instants of the BT1058 tests, from their count of milliseconds.
#pragma once

#include <cstdint>

#include "core/point.hpp"

namespace bt1058_test {

/// The instant that many milliseconds after the start of the board.
// uses-cert: stamp GOLD 01AE-905E-D331-9962
constexpr core::Instant<core::ms> at(std::int64_t ms) noexcept
{
    return core::Instant<core::ms>{core::Delay<core::ms>{ms}};
}

}  // namespace bt1058_test
