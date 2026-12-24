// uses-cert: stamp-file GOLD 647E-3568-F7A4-A54F
/// @file
/// Dispatch of the commands that need a token.
#include "commands/command_dispatcher.hpp"

namespace commands {

// uses-cert: stamp GOLD 88B5-F3DE-5C9E-83CB
std::optional<platform::ExplicitCommand> CommandDispatcher::token(
    CommandId id, Channel channel) const noexcept
{
    if (allows(id, channel) != Verdict::Allowed) {
        return std::nullopt;
    }
    const platform::CommandSource source = channel == Channel::Ble
        ? platform::CommandSource::Ble
        : platform::CommandSource::Http;
    return platform::CommandAuthority::fromCommand(
        platform::CommandLayerKey{}, source);
}

// uses-cert: stamp GOLD 909D-CB5C-C1B3-727A
platform::PlatformStatus CommandDispatcher::handleAnalog(
    CommandId id, Channel channel, power::IAnalogControl& control,
    core::Instant<core::ms> now) const
{
    if (id != CommandId::AnalogOn && id != CommandId::AnalogOff) {
        return std::unexpected(platform::PlatformError::BadArgument);
    }
    const auto command = token(id, channel);
    if (!command) {
        return std::unexpected(platform::PlatformError::Denied);
    }
    if (id == CommandId::AnalogOn) {
        return control.turnOn(*command, now);
    }
    const platform::PlatformStatus off = control.turnOff(*command);
    if (off) {
        keepOff(*command);
    }
    return off;
}

// uses-cert: stamp GOLD 6C5D-344C-82B6-B253
void CommandDispatcher::keepOff(
    const platform::ExplicitCommand& command) const
{
    if (preference_ == nullptr ||
        preference_->current() == power::AutoPreference::Off) {
        return;
    }
    // The domain is off; a failed write does not undo that.
    static_cast<void>(preference_->set(command, power::AutoPreference::Off));
}

// uses-cert: stamp GOLD A36B-44A2-508E-FD96
platform::PlatformStatus CommandDispatcher::cutAnalogForBattery(
    power::IAnalogControl& control) const
{
    return control.turnOff(platform::CommandAuthority::fromCommand(
        platform::CommandLayerKey{},
        platform::CommandSource::BatteryGuard));
}

// uses-cert: stamp GOLD 6A03-3006-98BA-F353
platform::PlatformStatus CommandDispatcher::cutAnalogForIdle(
    power::IAnalogControl& control) const
{
    return control.turnOff(platform::CommandAuthority::fromCommand(
        platform::CommandLayerKey{}, platform::CommandSource::IdleGuard));
}

// uses-cert: stamp GOLD 561D-0EE0-3D1E-1E46
platform::PlatformStatus CommandDispatcher::handleAnalogAuto(
    CommandId id, Channel channel,
    power::IAnalogPreference& preference) const
{
    if (id != CommandId::AnalogAutoOn && id != CommandId::AnalogAutoOff) {
        return std::unexpected(platform::PlatformError::BadArgument);
    }
    const auto command = token(id, channel);
    if (!command) {
        return std::unexpected(platform::PlatformError::Denied);
    }
    return preference.set(*command, id == CommandId::AnalogAutoOn
                                        ? power::AutoPreference::On
                                        : power::AutoPreference::Off);
}

// uses-cert: stamp GOLD 9911-A7A6-5551-0142
platform::PlatformStatus CommandDispatcher::handleBatteryFitted(
    CommandId id, Channel channel, power::IBatteryFitment& fitment,
    power::BatteryFitted fitted) const
{
    if (id != CommandId::BatteryFittedSet) {
        return std::unexpected(platform::PlatformError::BadArgument);
    }
    const auto command = token(id, channel);
    if (!command) {
        return std::unexpected(platform::PlatformError::Denied);
    }
    return fitment.set(*command, fitted);
}

// uses-cert: stamp GOLD 3341-0C1E-B348-7E38
std::optional<platform::ExplicitCommand> CommandDispatcher::presetToken(
    const power::IAnalogAutoPolicy& policy, PresetReason reason,
    core::Instant<core::ms> now) const
{
    const bool allowed = reason == PresetReason::Alarm
        ? policy.mayAlarmEnable(now)
        : policy.mayAutoEnable(now);
    if (!allowed) {
        return std::nullopt;
    }
    const platform::CommandSource source = reason == PresetReason::Alarm
        ? platform::CommandSource::Alarm
        : platform::CommandSource::UserPreset;
    return platform::CommandAuthority::fromCommand(
        platform::CommandLayerKey{}, source);
}

}  // namespace commands
