// uses-cert: stamp-file GOLD 1514-3A0F-9A77-D451
/// @file
/// The sleep countdown.

#include "svc/sleep_timer.hpp"

#include <algorithm>

namespace svc {
// uses-cert: stamp GOLD 8F04-3DDC-A5B7-FB9D
void SleepTimer::start(SleepMinutes length,
                       core::Instant<core::ms> now) noexcept
{
    countdown_ = Countdown{now, core::convertTo<core::ms>(length.value())};
}

// uses-cert: stamp GOLD 2F6D-98F9-E76A-5D3F
bool SleepTimer::active() const noexcept { return countdown_.has_value(); }

// uses-cert: stamp GOLD 9074-DB9E-36D2-546A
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

// uses-cert: stamp GOLD EA93-CFF4-B248-013D
std::optional<core::Delay<core::ms>> SleepTimer::remaining(
    core::Instant<core::ms> now) const
{
    if (!countdown_) {
        return std::nullopt;
    }
    return timeLeft(*countdown_, now);
}

// uses-cert: stamp GOLD 210E-C2A7-F135-1C03
core::Delay<core::ms> SleepTimer::timeLeft(const Countdown& countdown,
                                           core::Instant<core::ms> now)
{
    const core::Delay<core::ms> nothing{0};
    const auto elapsed = std::max(now - countdown.start, nothing);
    return std::max(countdown.duration - elapsed, nothing);
}

// uses-cert: stamp GOLD 319F-619D-134A-E193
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

// uses-cert: stamp GOLD 223E-39C9-1632-8E63
void SleepTimer::cancel() noexcept { countdown_.reset(); }

}  // namespace svc
