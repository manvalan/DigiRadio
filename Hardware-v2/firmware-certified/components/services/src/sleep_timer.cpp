// uses-cert: stamp-file GOLD C9C0-2A9B-DC57-A27C
/// @file
/// The sleep countdown.

#include "svc/sleep_timer.hpp"

#include "svc/sleep_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD 43F5-829D-5BB5-E416
std::expected<void, SleepError> SleepTimer::start(std::uint32_t minutes,
                                                  std::uint32_t nowMs)
{
    if (minutes < kMinSleepMinutes || minutes > kMaxSleepMinutes) {
        return std::unexpected(SleepError::OutOfRange);
    }
    countdown_ = Countdown{nowMs, minutes * kMsPerSleepMinute};
    return {};
}

// uses-cert: stamp GOLD 3F3D-F8C1-633C-866E
bool SleepTimer::active() const noexcept { return countdown_.has_value(); }

// uses-cert: stamp GOLD E231-418A-B336-9294
SleepStep SleepTimer::tick(std::uint32_t nowMs)
{
    if (!countdown_ ||
        nowMs - countdown_->startMs < countdown_->durationMs) {
        return {SleepAction::Nothing, 0};
    }
    countdown_.reset();
    return {SleepAction::Standby, 0};
}

}  // namespace svc
