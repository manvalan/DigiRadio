// uses-cert: stamp-file GOLD 6CE6-22B4-E339-E418
/// @file
/// When a critical battery switches the board off.
#include "power/shutdown_policy.hpp"

#include "power/shutdown_constants.hpp"

namespace power {

// uses-cert: stamp GOLD 55CE-4804-AEBD-2FC7
void ShutdownPolicy::observe(BatteryState state, ShutdownGate gate,
                             core::Instant<core::ms> now) noexcept
{
    const bool counts =
        state == BatteryState::Critical && gate == ShutdownGate::Open;
    if (!counts || (since_.has_value() && now < *since_)) {
        since_.reset();
    }
    if (counts && !since_.has_value()) {
        since_ = now;
    }
}

// uses-cert: stamp GOLD 286F-26FE-00D3-E220
ShutdownVerdict ShutdownPolicy::verdict(
    core::Instant<core::ms> now) const noexcept
{
    const bool lasted = since_.has_value() && now >= *since_ &&
        now - *since_ >= kShutdownGrace;
    return lasted ? ShutdownVerdict::ShutDown : ShutdownVerdict::Wait;
}

}  // namespace power
