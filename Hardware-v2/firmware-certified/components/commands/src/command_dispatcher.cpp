// uses-cert: stamp-file GOLD 8651-DE58-FD7C-B950
/// @file
/// Dispatch of the commands that need a token.
#include "commands/command_dispatcher.hpp"

namespace commands {

// uses-cert: stamp GOLD CE96-88C7-6EEB-B5A0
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

// uses-cert: stamp GOLD F94F-C833-918A-51AB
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
    return control.turnOff(*command);
}

// uses-cert: stamp GOLD BA1F-3EFA-CFA7-238B
platform::PlatformStatus CommandDispatcher::cutAnalogForBattery(
    power::IAnalogControl& control) const
{
    return control.turnOff(platform::CommandAuthority::fromCommand(
        platform::CommandLayerKey{},
        platform::CommandSource::BatteryGuard));
}

// uses-cert: stamp GOLD FF90-16A1-1B73-3E5C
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

// uses-cert: stamp GOLD 935C-79B1-C20B-F6C6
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

// uses-cert: stamp GOLD 933C-5FB9-D1B6-7EC6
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
