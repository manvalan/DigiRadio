// uses-cert: stamp-file GOLD 5C30-516B-8EDE-2693
/// @file
/// Dispatch of the commands that need a token.
#include "commands/command_dispatcher.hpp"

namespace commands {

// uses-cert: stamp GOLD F6E3-2BFD-A5C3-3A0C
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

// uses-cert: stamp GOLD FD32-53C9-086C-5131
platform::PlatformStatus CommandDispatcher::handleAnalog(
    CommandId id, Channel channel, power::IAnalogControl& control,
    std::uint32_t nowMs) const
{
    if (id != CommandId::AnalogOn && id != CommandId::AnalogOff) {
        return std::unexpected(platform::PlatformError::BadArgument);
    }
    const auto command = token(id, channel);
    if (!command) {
        return std::unexpected(platform::PlatformError::Denied);
    }
    if (id == CommandId::AnalogOn) {
        return control.turnOn(*command, nowMs);
    }
    return control.turnOff(*command);
}

// uses-cert: stamp GOLD 58E7-4B5A-C7E7-3FA6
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

// uses-cert: stamp GOLD 77A2-D997-FC23-1AC8
std::optional<platform::ExplicitCommand> CommandDispatcher::presetToken(
    const power::IAnalogAutoPolicy& policy, PresetReason reason,
    std::uint32_t nowMs) const
{
    const bool allowed = reason == PresetReason::Alarm
        ? policy.mayAlarmEnable(nowMs)
        : policy.mayAutoEnable(nowMs);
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
