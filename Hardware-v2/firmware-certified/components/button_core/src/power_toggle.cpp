// uses-cert: stamp-file GOLD 7A0E-60B1-75F1-D465
/// @file
/// The touch of the button over the stop and the start of a person.
#include "button/power_toggle.hpp"

namespace button {

namespace {

/// What the health card says of a refusal.
// uses-cert: stamp GOLD 4C46-EE9A-1C05-B509
ToggleOutcome refusalOf(platform::PlatformError error) noexcept
{
    if (error == platform::PlatformError::OtaInProgress) {
        return ToggleOutcome::RefusedOta;
    }
    if (error == platform::PlatformError::BatteryCritical) {
        return ToggleOutcome::RefusedBattery;
    }
    return error == platform::PlatformError::RestartPending
               ? ToggleOutcome::RefusedRestart
               : ToggleOutcome::Failed;
}

}  // namespace

// uses-cert: stamp GOLD 76E1-F9D7-0CC7-682C
PowerToggle::PowerToggle(const TogglePorts& ports) noexcept : ports_{ports}
{
}

// uses-cert: stamp GOLD E499-EE60-DA25-85AE
ToggleOutcome PowerToggle::onTap(core::Instant<core::ms> now)
{
    if (ports_.update.inProgress()) {
        return ToggleOutcome::RefusedOta;
    }
    if (heldByTheApp(now)) {
        return wake(now);
    }
    return wantsOff(now) ? switchOff(now) : switchOn(now);
}

/// The mute of a stop holds the standby too: that one is not the app's.
// uses-cert: stamp GOLD 2C39-F363-BB6C-4C98
bool PowerToggle::heldByTheApp(core::Instant<core::ms> now) const
{
    return ports_.standby.held() &&
           ports_.listening.view(now).state !=
               power::ListeningState::Stopping;
}

// uses-cert: stamp GOLD AB9B-BF21-8711-6693
ToggleOutcome PowerToggle::wake(core::Instant<core::ms> now)
{
    // The start first: a restart that refuses it keeps the radio silent.
    const auto asked =
        ports_.start.start(std::nullopt, commands::Channel::Button, now);
    if (!asked) {
        return refusalOf(asked.error());
    }
    // A start that reopened the sound itself left the standby: no second
    // unmute goes to the chip.
    if (!ports_.standby.held()) {
        return ToggleOutcome::Woke;
    }
    const auto left = ports_.standby.wake();
    if (left) {
        return ToggleOutcome::Woke;
    }
    return left.error() == WakeRefusal::SoundHeld ? ToggleOutcome::RefusedHeld
                                                  : ToggleOutcome::Failed;
}

/// A radio still on while it mutes to stop counts as off for a touch.
// uses-cert: stamp GOLD 84C5-2BC2-1B99-3302
bool PowerToggle::wantsOff(core::Instant<core::ms> now) const
{
    return ports_.analog.state(now).state == power::AnalogState::On &&
           ports_.listening.view(now).state !=
               power::ListeningState::Stopping;
}

// uses-cert: stamp GOLD 8E49-F95F-C318-A49C
ToggleOutcome PowerToggle::switchOn(core::Instant<core::ms> now)
{
    const auto asked =
        ports_.start.start(std::nullopt, commands::Channel::Button, now);
    return asked ? ToggleOutcome::TurnedOn : refusalOf(asked.error());
}

// uses-cert: stamp GOLD 3671-EAED-DDE0-71FF
ToggleOutcome PowerToggle::switchOff(core::Instant<core::ms> now)
{
    const auto asked = ports_.stop.stop(commands::Channel::Button, now);
    return asked ? ToggleOutcome::TurnedOff : refusalOf(asked.error());
}

}  // namespace button
