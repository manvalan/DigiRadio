// uses-cert: stamp-file GOLD B2F2-D8D5-C99E-F4A4
/// @file
/// The sleep countdown.

#include "svc/sleep_timer.hpp"

namespace svc {
namespace {

/// A tick that asks for no change of volume.
// uses-cert: stamp GOLD 5F67-7545-767A-AB16
constexpr SleepStep plainStep(SleepAction action)
{
    return {action, core::Level<core::dB>{0}};
}

}  // namespace

// uses-cert: stamp GOLD 28CC-EF75-8101-936D
void SleepTimer::start(SleepMinutes length,
                       core::Instant<core::ms> now) noexcept
{
    countdown_ = Countdown{now, core::convertTo<core::ms>(length.value())};
}

// uses-cert: stamp GOLD 4A40-5136-F8DB-5C03
bool SleepTimer::active() const noexcept { return countdown_.has_value(); }

// uses-cert: stamp GOLD DFF0-F372-0653-7D3C
SleepStep SleepTimer::tick(core::Instant<core::ms> now)
{
    if (!countdown_) {
        return plainStep(SleepAction::Nothing);
    }
    const core::Delay<core::ms> elapsed = now - countdown_->start;
    if (elapsed < countdown_->duration) {
        return stepBeforeEnd(countdown_->duration - elapsed);
    }
    countdown_.reset();
    return plainStep(SleepAction::Standby);
}

// uses-cert: stamp GOLD ED92-5AF3-AB52-C8E5
SleepStep SleepTimer::stepBeforeEnd(core::Delay<core::ms> remaining)
{
    if (remaining > kSleepFadeOut) {
        return plainStep(SleepAction::Nothing);
    }
    const core::Delay<core::ms> faded = kSleepFadeOut - remaining;
    const auto attenuation = static_cast<core::dB::Rep>(
        faded.value() * kSleepFadeOutFloor.value() / kSleepFadeOut.value());
    return {SleepAction::FadeOut, core::Level<core::dB>{attenuation}};
}

// uses-cert: stamp GOLD 49FD-71F4-9746-C7D5
void SleepTimer::cancel() noexcept { countdown_.reset(); }

}  // namespace svc
