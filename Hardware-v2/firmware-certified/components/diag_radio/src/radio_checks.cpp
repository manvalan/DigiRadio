// uses-cert: stamp-file GOLD D51B-5993-FFDC-B20E
/// @file
/// The radio checks over one health.

#include "diag_radio/radio_checks.hpp"

namespace diag {

// uses-cert: stamp GOLD 457D-96C5-F5CC-2662
RadioChecks::RadioChecks(const core::IMonotonicClock& clock) noexcept
    : radio(health, clock), store(health, clock)
{
}

}  // namespace diag
