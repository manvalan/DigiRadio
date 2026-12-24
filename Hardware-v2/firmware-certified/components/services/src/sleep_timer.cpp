// uses-cert: stamp-file GOLD 536D-B8DF-C134-2C50
/// @file
/// The sleep countdown.

#include "svc/sleep_timer.hpp"

#include <algorithm>

namespace svc {
// uses-cert: stamp GOLD 7DDC-A623-57A3-3E8B
void SleepTimer::start(SleepMinutes length,
                       core::Instant<core::ms> now) noexcept
{
    countdown_ = Countdown{now, core::convertTo<core::ms>(length.value())};
}

// uses-cert: stamp GOLD 9AD1-E864-628C-341F
bool SleepTimer::active() const noexcept { return countdown_.has_value(); }

// uses-cert: stamp GOLD 5FC3-B578-C339-9FF7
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
    return StandbyStep{};
}

// uses-cert: stamp GOLD 10C6-60F9-1B5A-2B1B
std::optional<core::Delay<core::ms>> SleepTimer::remaining(
    core::Instant<core::ms> now) const
{
    if (!countdown_) {
        return std::nullopt;
    }
    return timeLeft(*countdown_, now);
}

// uses-cert: stamp GOLD EE21-19A2-F237-50A8
core::Delay<core::ms> SleepTimer::timeLeft(const Countdown& countdown,
                                           core::Instant<core::ms> now)
{
    const core::Delay<core::ms> nothing{0};
    const auto elapsed = std::max(now - countdown.start, nothing);
    return std::max(countdown.duration - elapsed, nothing);
}

// uses-cert: stamp GOLD 269B-A285-7FED-85D6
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

// uses-cert: stamp GOLD EDBF-2190-3E55-C6F1
void SleepTimer::cancel() noexcept { countdown_.reset(); }

}  // namespace svc
