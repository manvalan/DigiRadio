// uses-cert: stamp-file GOLD FB48-C342-864B-59FE
/// @file
/// The sleep countdown.

#include "svc/sleep_timer.hpp"

#include "svc/sleep_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD 984D-AB08-B65D-B68F
std::expected<void, SleepError> SleepTimer::start(std::uint32_t minutes,
                                                  std::uint32_t nowMs)
{
    if (minutes < kMinSleepMinutes || minutes > kMaxSleepMinutes) {
        return std::unexpected(SleepError::OutOfRange);
    }
    countdown_ = Countdown{nowMs, minutes * kMsPerSleepMinute};
    return {};
}

// uses-cert: stamp GOLD 43CB-5B3F-7E95-6109
bool SleepTimer::active() const noexcept { return countdown_.has_value(); }

// uses-cert: stamp GOLD 6DA1-3CE6-A647-2B71
SleepStep SleepTimer::tick(std::uint32_t nowMs)
{
    if (!countdown_) {
        return {SleepAction::Nothing, 0};
    }
    const std::uint32_t elapsedMs = nowMs - countdown_->startMs;
    if (elapsedMs < countdown_->durationMs) {
        return stepBeforeEnd(countdown_->durationMs - elapsedMs);
    }
    countdown_.reset();
    return {SleepAction::Standby, 0};
}

// uses-cert: stamp GOLD EA0A-802D-C112-E2BF
SleepStep SleepTimer::stepBeforeEnd(std::uint32_t remainingMs)
{
    if (remainingMs > kSleepFadeOutMs) {
        return {SleepAction::Nothing, 0};
    }
    const auto fadedMs = static_cast<int>(kSleepFadeOutMs - remainingMs);
    return {SleepAction::FadeOut,
            fadedMs * kSleepFadeOutFloorDb /
                static_cast<int>(kSleepFadeOutMs)};
}

}  // namespace svc
