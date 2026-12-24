// uses-cert: stamp-file GOLD 8E51-5024-2F8C-0EE1
/// @file
/// Reading of the clock of the board.

#include "compose/monotonic_millis_clock.hpp"

namespace compose {

// uses-cert: stamp GOLD 8BFE-4D0A-BD1F-83D8
MonotonicMillisClock::MonotonicMillisClock(
    const core::IMonotonicClock& board) noexcept
    : board_(board)
{
}

// uses-cert: stamp GOLD 0493-BDD8-DF6E-D7EF
core::Instant<core::ms> MonotonicMillisClock::now() const
{
    return board_.now();
}

}  // namespace compose
