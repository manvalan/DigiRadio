// uses-cert: stamp-file GOLD 7FBF-9660-C5B5-50F5
/// @file
/// The local time of a synchronized device.

#include "svc/clock.hpp"

#include "svc/rome_time.hpp"

namespace svc {

// uses-cert: stamp GOLD CF90-FF29-7C8A-993C
std::expected<LocalTime, ClockError> Clock::now(
    std::int64_t epochSeconds) const
{
    if (state_ == ClockState::NotSynced) {
        return std::unexpected(ClockError::NotSynced);
    }
    return RomeTime::fromUtc(epochSeconds);
}

// uses-cert: stamp GOLD D1E3-6F93-38B5-6D3D
ClockState Clock::state() const noexcept { return state_; }

}  // namespace svc
