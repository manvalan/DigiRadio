// uses-cert: stamp-file GOLD 5EE1-C3E5-CB5B-122F
/// @file
/// The touch of the button over the stop and the start of a person.
#include "button/power_toggle.hpp"

namespace button {

namespace {

/// What the health card says of a refusal.
// uses-cert: stamp GOLD 05B4-5354-86E4-3820
ToggleOutcome refusalOf(platform::PlatformError error) noexcept
{
    if (error == platform::PlatformError::OtaInProgress) {
        return ToggleOutcome::RefusedOta;
    }
    return error == platform::PlatformError::RestartPending
               ? ToggleOutcome::RefusedRestart
               : ToggleOutcome::Failed;
}

}  // namespace

// uses-cert: stamp GOLD BCD3-492C-FE6C-377B
PowerToggle::PowerToggle(const TogglePorts& ports) noexcept : ports_{ports}
{
}

// uses-cert: stamp GOLD 5DC5-6CAA-1E59-9DB2
ToggleOutcome PowerToggle::onTap(core::Instant<core::ms> now)
{
    if (ports_.update.inProgress()) {
        return ToggleOutcome::RefusedOta;
    }
    return ports_.analog.state(now).state == power::AnalogState::On
               ? switchOff(now)
               : switchOn(now);
}

// uses-cert: stamp GOLD 743F-13E8-05A0-4A7B
ToggleOutcome PowerToggle::switchOn(core::Instant<core::ms> now)
{
    const auto asked =
        ports_.start.start(std::nullopt, commands::Channel::Button, now);
    return asked ? ToggleOutcome::TurnedOn : refusalOf(asked.error());
}

// uses-cert: stamp GOLD 477E-74C0-C5B2-475F
ToggleOutcome PowerToggle::switchOff(core::Instant<core::ms> now)
{
    const auto asked = ports_.stop.stop(commands::Channel::Button, now);
    return asked ? ToggleOutcome::TurnedOff : refusalOf(asked.error());
}

}  // namespace button
