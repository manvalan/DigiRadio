// uses-cert: stamp-file GOLD 96B8-020E-E973-780B
/// @file
/// The sleep countdown.

#include "svc/sleep_timer.hpp"

#include "svc/sleep_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD 0538-D2A5-CC97-1836
std::expected<void, SleepError> SleepTimer::start(std::uint32_t minutes,
                                                  std::uint32_t nowMs)
{
    if (minutes < kMinSleepMinutes || minutes > kMaxSleepMinutes) {
        return std::unexpected(SleepError::OutOfRange);
    }
    countdown_ = Countdown{nowMs, minutes * kMsPerSleepMinute};
    return {};
}

// uses-cert: stamp GOLD 29EF-F038-3A66-7D97
bool SleepTimer::active() const noexcept { return countdown_.has_value(); }

// uses-cert: stamp GOLD 4907-8BDF-E5CB-C8FC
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

// uses-cert: stamp GOLD ED19-741A-B8DA-6D73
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

// uses-cert: stamp GOLD 1339-0865-706C-3D62
void SleepTimer::cancel() noexcept { countdown_.reset(); }

}  // namespace svc
