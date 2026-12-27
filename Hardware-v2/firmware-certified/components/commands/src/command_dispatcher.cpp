// uses-cert: stamp-file GOLD FD53-8A0A-6768-0590
/// @file
/// Dispatch of the commands that need a token.
#include "commands/command_dispatcher.hpp"

#include <array>
#include <cstddef>

namespace commands {

namespace {

/// Who sends a command over each channel, in the order of Channel.
constexpr std::array kSourceOfChannel{platform::CommandSource::Http,
                                      platform::CommandSource::Ble,
                                      platform::CommandSource::Button};

}  // namespace

// uses-cert: stamp GOLD FE5F-4029-ACAA-2766
std::optional<platform::ExplicitCommand> CommandDispatcher::token(
    CommandId id, Channel channel) const noexcept
{
    if (allows(id, channel) != Verdict::Allowed) {
        return std::nullopt;
    }
    return platform::CommandAuthority::fromCommand(
        platform::CommandLayerKey{},
        kSourceOfChannel[static_cast<std::size_t>(channel)]);
}

// uses-cert: stamp GOLD E94E-8FC1-4A9B-5487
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

// uses-cert: stamp GOLD B170-8309-7C66-0ABC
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

// uses-cert: stamp GOLD 4A5A-207F-ACB4-DA18
platform::PlatformStatus CommandDispatcher::cutAnalogForBattery(
    power::IAnalogControl& control) const
{
    return control.turnOff(platform::CommandAuthority::fromCommand(
        platform::CommandLayerKey{},
        platform::CommandSource::BatteryGuard));
}

// uses-cert: stamp GOLD EC69-7334-9824-F4A8
platform::PlatformStatus CommandDispatcher::cutAnalogForIdle(
    power::IAnalogControl& control) const
{
    return control.turnOff(platform::CommandAuthority::fromCommand(
        platform::CommandLayerKey{}, platform::CommandSource::IdleGuard));
}

// uses-cert: stamp GOLD 4092-9D21-4966-75A8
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

// uses-cert: stamp GOLD 5B1F-0E4D-B128-1892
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

// uses-cert: stamp GOLD E9A6-EA32-E84D-3075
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

// uses-cert: stamp GOLD 6F27-6C1D-21BB-6E48
std::optional<platform::ExplicitCommand> CommandDispatcher::alarmPowerToken(
    const power::IAnalogAutoPolicy& policy, core::Instant<core::ms> now) const
{
    if (!policy.mayAlarmPowerOn(now)) {
        return std::nullopt;
    }
    return platform::CommandAuthority::fromCommand(
        platform::CommandLayerKey{}, platform::CommandSource::Alarm);
}

}  // namespace commands
