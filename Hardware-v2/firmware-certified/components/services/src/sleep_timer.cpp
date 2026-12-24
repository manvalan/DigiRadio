// uses-cert: stamp-file GOLD E5D8-5425-FC9D-D46A
/// @file
/// The sleep countdown.

#include "svc/sleep_timer.hpp"

#include <algorithm>

namespace svc {
// uses-cert: stamp GOLD 8C25-1145-2267-B543
void SleepTimer::start(SleepMinutes length,
                       core::Instant<core::ms> now) noexcept
{
    countdown_ = Countdown{now, length.value()};
}

// uses-cert: stamp GOLD 563B-93CF-FDA8-37BB
bool SleepTimer::active() const noexcept { return countdown_.has_value(); }

// uses-cert: stamp GOLD EDAA-9384-D48C-08C0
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

// uses-cert: stamp GOLD 7755-1990-1114-3AD2
std::optional<core::Delay<core::ms>> SleepTimer::remaining(
    core::Instant<core::ms> now) const
{
    if (!countdown_) {
        return std::nullopt;
    }
    return timeLeft(*countdown_, now);
}

// uses-cert: stamp GOLD 7E19-9E15-8072-E7BF
core::Delay<minute> SleepTimer::chosen() const noexcept
{
    return countdown_ ? countdown_->length : core::Delay<minute>{0};
}

// uses-cert: stamp GOLD C443-462D-5F37-AA6F
core::Delay<core::ms> SleepTimer::timeLeft(const Countdown& countdown,
                                           core::Instant<core::ms> now)
{
    const core::Delay<core::ms> nothing{0};
    const auto elapsed = std::max(now - countdown.start, nothing);
    const auto duration = core::convertTo<core::ms>(countdown.length);
    return std::max(duration - elapsed, nothing);
}

// uses-cert: stamp GOLD CBFC-6F13-B878-EAD8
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

// uses-cert: stamp GOLD 4F94-C534-094B-AD52
void SleepTimer::cancel() noexcept { countdown_.reset(); }

}  // namespace svc
