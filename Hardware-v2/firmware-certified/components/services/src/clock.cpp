// uses-cert: stamp-file GOLD A074-0276-73F4-943E
/// @file
/// The local time of a synchronized device.

#include "svc/clock.hpp"

#include "svc/rome_time.hpp"

namespace svc {

// uses-cert: stamp GOLD 6FC6-2C2A-8D36-E765
std::expected<LocalTime, ClockError> Clock::now(
    UtcTime utc) const
{
    if (state_ == ClockState::NotSynced) {
        return std::unexpected(ClockError::NotSynced);
    }
    return RomeTime::fromUtc(utc);
}

// uses-cert: stamp GOLD 667D-35EB-8D78-20E5
ClockState Clock::state() const noexcept { return state_; }

// uses-cert: stamp GOLD F779-FB69-BDF4-6C66
void Clock::markSynced() noexcept { state_ = ClockState::Synced; }

}  // namespace svc
