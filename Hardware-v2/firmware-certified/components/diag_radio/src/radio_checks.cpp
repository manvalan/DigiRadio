// uses-cert: stamp-file GOLD 9447-1E97-E7FA-FFA3
/// @file
/// The radio checks over one health.

#include "diag_radio/radio_checks.hpp"

namespace diag {

// uses-cert: stamp GOLD 149B-BE28-021A-E034
RadioChecks::RadioChecks(const core::IMonotonicClock& clock) noexcept
    : radio(health, clock), store(health, clock)
{
}

}  // namespace diag
