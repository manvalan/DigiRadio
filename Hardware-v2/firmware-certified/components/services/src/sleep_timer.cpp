// uses-cert: stamp-file GOLD 200D-886B-3001-330D
/// @file
/// The sleep countdown.

#include "svc/sleep_timer.hpp"

#include <algorithm>

namespace svc {
// uses-cert: stamp GOLD 9912-D938-4CFF-A601
void SleepTimer::start(SleepMinutes length,
                       core::Instant<core::ms> now) noexcept
{
    countdown_ = Countdown{now, length.value()};
}

// uses-cert: stamp GOLD B595-D242-1418-4C1E
bool SleepTimer::active() const noexcept { return countdown_.has_value(); }

// uses-cert: stamp GOLD B586-D3C8-C620-E2BD
SleepStep SleepTimer::tick(core::Instant<core::ms> now)
{
    if (!countdown_) {
        return NoStep{};
    }
    const core::Delay<core::ms> left = timeLeft(*countdown_, now);
    if (left > core::Delay<core::ms>{0}) {
        return stepBeforeEnd(left);
    }
    countdown_.reset();
    return EndStep{};
}

// uses-cert: stamp GOLD F463-B739-A5AC-038B
std::optional<core::Delay<core::ms>> SleepTimer::remaining(
    core::Instant<core::ms> now) const
{
    if (!countdown_) {
        return std::nullopt;
    }
    return timeLeft(*countdown_, now);
}

// uses-cert: stamp GOLD DC6B-2CDF-981B-0716
core::Delay<minute> SleepTimer::chosen() const noexcept
{
    return countdown_ ? countdown_->length : core::Delay<minute>{0};
}

// uses-cert: stamp GOLD 3E9A-1DB4-DE83-E7DB
core::Delay<core::ms> SleepTimer::timeLeft(const Countdown& countdown,
                                           core::Instant<core::ms> now)
{
    const core::Delay<core::ms> nothing{0};
    const auto elapsed = std::max(now - countdown.start, nothing);
    const auto duration = core::convertTo<core::ms>(countdown.length);
    return std::max(duration - elapsed, nothing);
}

// uses-cert: stamp GOLD DC6D-62D7-0E3B-DBE3
SleepStep SleepTimer::stepBeforeEnd(core::Delay<core::ms> remaining)
{
    if (remaining > kSleepFadeOut) {
        return NoStep{};
    }
    const core::Delay<core::ms> faded = kSleepFadeOut - remaining;
    const auto percent = static_cast<core::percent::Rep>(
        faded.value() * core::PercentRange::kMax.value() /
        kSleepFadeOut.value());
    // Time is left, so less than the whole fade has passed.
    return FadeStep{*FadeProgress::make(core::Ratio<core::percent>{percent})};
}

// uses-cert: stamp GOLD 1856-75FD-0A51-9E5E
void SleepTimer::cancel() noexcept { countdown_.reset(); }

}  // namespace svc
