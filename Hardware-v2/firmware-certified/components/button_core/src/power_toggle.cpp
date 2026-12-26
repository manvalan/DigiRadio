// uses-cert: stamp-file GOLD 35B6-66EB-DF01-81C2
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

// uses-cert: stamp GOLD 8E83-C586-F15D-E168
PowerToggle::PowerToggle(const TogglePorts& ports) noexcept : ports_{ports}
{
}

// uses-cert: stamp GOLD 3F1C-E399-0DA4-BAB9
ToggleOutcome PowerToggle::onTap(core::Instant<core::ms> now)
{
    if (ports_.update.inProgress()) {
        return ToggleOutcome::RefusedOta;
    }
    return wantsOff(now) ? switchOff(now) : switchOn(now);
}

/// A radio still on while it mutes to stop counts as off for a touch.
// uses-cert: stamp GOLD 564B-BC96-FF19-8F03
bool PowerToggle::wantsOff(core::Instant<core::ms> now) const
{
    return ports_.analog.state(now).state == power::AnalogState::On &&
           ports_.listening.view(now).state !=
               power::ListeningState::Stopping;
}

// uses-cert: stamp GOLD 7470-3012-97A3-EB7B
ToggleOutcome PowerToggle::switchOn(core::Instant<core::ms> now)
{
    const auto asked =
        ports_.start.start(std::nullopt, commands::Channel::Button, now);
    return asked ? ToggleOutcome::TurnedOn : refusalOf(asked.error());
}

// uses-cert: stamp GOLD 0201-464D-5F30-C0F5
ToggleOutcome PowerToggle::switchOff(core::Instant<core::ms> now)
{
    const auto asked = ports_.stop.stop(commands::Channel::Button, now);
    return asked ? ToggleOutcome::TurnedOff : refusalOf(asked.error());
}

}  // namespace button
