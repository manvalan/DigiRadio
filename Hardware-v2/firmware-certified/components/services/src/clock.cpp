// uses-cert: stamp-file GOLD F113-DDF6-F317-A1E9
/// @file
/// The local time of a synchronized device.

#include "svc/clock.hpp"

#include "svc/rome_time.hpp"

namespace svc {

// uses-cert: stamp GOLD 3EB6-9E41-F3A0-5ED3
std::expected<LocalTime, ClockError> Clock::now(
    std::int64_t epochSeconds) const
{
    if (state_ == ClockState::NotSynced) {
        return std::unexpected(ClockError::NotSynced);
    }
    return RomeTime::fromUtc(epochSeconds);
}

// uses-cert: stamp GOLD 5CC4-97C6-5CA4-31DF
ClockState Clock::state() const noexcept { return state_; }

// uses-cert: stamp GOLD 0939-5348-67E5-38E2
void Clock::markSynced() noexcept { state_ = ClockState::Synced; }

}  // namespace svc
