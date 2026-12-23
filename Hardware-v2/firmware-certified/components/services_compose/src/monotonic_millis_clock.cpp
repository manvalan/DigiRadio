// uses-cert: stamp-file GOLD E2FC-6163-E9B3-89E5
/// @file
/// Reading of the clock of the board.

#include "compose/monotonic_millis_clock.hpp"

namespace compose {

// uses-cert: stamp GOLD D770-87CF-BCEF-DED9
MonotonicMillisClock::MonotonicMillisClock(
    const core::IMonotonicClock& board) noexcept
    : board_(board)
{
}

// uses-cert: stamp GOLD E9BB-3528-7EF6-6C70
core::Instant<core::ms> MonotonicMillisClock::now() const
{
    return board_.now();
}

}  // namespace compose
