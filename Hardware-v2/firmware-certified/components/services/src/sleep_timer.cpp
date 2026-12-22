// uses-cert: stamp-file GOLD 406B-EE8F-862A-4B30
/// @file
/// The sleep countdown.

#include "svc/sleep_timer.hpp"

#include <algorithm>

namespace svc {
// uses-cert: stamp GOLD 28CC-EF75-8101-936D
void SleepTimer::start(SleepMinutes length,
                       core::Instant<core::ms> now) noexcept
{
    countdown_ = Countdown{now, core::convertTo<core::ms>(length.value())};
}

// uses-cert: stamp GOLD 4A40-5136-F8DB-5C03
bool SleepTimer::active() const noexcept { return countdown_.has_value(); }

// uses-cert: stamp GOLD 13AF-FBD8-9D24-5E7B
SleepStep SleepTimer::tick(core::Instant<core::ms> now)
{
    if (!countdown_) {
        return NoStep{};
    }
    const core::Delay<core::ms> elapsed = std::max(
        now - countdown_->start, core::Delay<core::ms>{0});
    if (elapsed < countdown_->duration) {
        return stepBeforeEnd(countdown_->duration - elapsed);
    }
    countdown_.reset();
    return StandbyStep{};
}

// uses-cert: stamp GOLD 367A-6134-0019-2997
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

// uses-cert: stamp GOLD 49FD-71F4-9746-C7D5
void SleepTimer::cancel() noexcept { countdown_.reset(); }

}  // namespace svc
