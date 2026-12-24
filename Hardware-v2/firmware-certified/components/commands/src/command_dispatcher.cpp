// uses-cert: stamp-file GOLD B801-CF6A-897B-F3D3
/// @file
/// Dispatch of the commands that need a token.
#include "commands/command_dispatcher.hpp"

namespace commands {

// uses-cert: stamp GOLD 2160-29B4-C08C-5261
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

// uses-cert: stamp GOLD B68B-76F3-A9E4-DF04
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

// uses-cert: stamp GOLD D4C5-019A-8EFC-540B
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

// uses-cert: stamp GOLD 9A92-23BA-5D24-BD10
platform::PlatformStatus CommandDispatcher::cutAnalogForBattery(
    power::IAnalogControl& control) const
{
    return control.turnOff(platform::CommandAuthority::fromCommand(
        platform::CommandLayerKey{},
        platform::CommandSource::BatteryGuard));
}

// uses-cert: stamp GOLD F530-8E2F-CE1C-D320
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

// uses-cert: stamp GOLD 3A93-5B26-32E1-7260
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

// uses-cert: stamp GOLD 7D2D-B4F0-C863-6721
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
