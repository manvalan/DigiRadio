// uses-cert: stamp-file GOLD 29D3-D2E8-D9F5-12E4
/// @file
/// Dispatch of the commands that need a token.
#include "commands/command_dispatcher.hpp"

namespace commands {

// uses-cert: stamp GOLD 7827-B9F6-AAFB-A49D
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

// uses-cert: stamp GOLD 98D2-C509-D687-673E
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

// uses-cert: stamp GOLD 1618-D4D5-720A-8E7E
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

// uses-cert: stamp GOLD 19DF-4B45-2E54-7052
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
