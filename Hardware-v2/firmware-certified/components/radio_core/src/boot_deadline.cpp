// uses-cert: stamp-file GOLD B00C-564B-F5C2-1EF8
/// @file
/// Time limit of one boot.

#include "radio/boot_deadline.hpp"

#include "radio/transport_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD 79D6-E785-59BB-FB29
BootDeadline::BootDeadline(const core::IMonotonicClock& clock) noexcept
    : clock_(clock), start_(clock.now())
{
}

// uses-cert: stamp GOLD 2BF5-CA8D-BA0C-C96F
core::Delay<core::ms> BootDeadline::elapsed() const
{
    return clock_.now() - start_;
}

// uses-cert: stamp GOLD 5FB2-BE07-3681-1273
RadioStatus BootDeadline::inTime() const
{
    if (elapsed() > kBootTimeout) {
        return std::unexpected(RadioError::Timeout);
    }
    return {};
}

}  // namespace radio
