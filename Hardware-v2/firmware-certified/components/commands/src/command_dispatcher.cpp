// uses-cert: stamp-file GOLD 995C-F31E-49A1-B032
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

// uses-cert: stamp GOLD 3BA5-D261-A03C-ADC3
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

// uses-cert: stamp GOLD 6526-BBD3-771F-D585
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

// uses-cert: stamp GOLD 5E7F-DB6F-F741-3E68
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

// uses-cert: stamp GOLD 2809-63C9-EE4E-5158
platform::PlatformStatus CommandDispatcher::cutAnalogForBattery(
    power::IAnalogControl& control) const
{
    return control.turnOff(platform::CommandAuthority::fromCommand(
        platform::CommandLayerKey{},
        platform::CommandSource::BatteryGuard));
}

// uses-cert: stamp GOLD FD03-F67A-2855-D558
platform::PlatformStatus CommandDispatcher::cutAnalogForIdle(
    power::IAnalogControl& control) const
{
    return control.turnOff(platform::CommandAuthority::fromCommand(
        platform::CommandLayerKey{}, platform::CommandSource::IdleGuard));
}

// uses-cert: stamp GOLD D1D5-BEA7-6113-0A1A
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

// uses-cert: stamp GOLD 584B-816D-776E-12A9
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

// uses-cert: stamp GOLD FCE8-65FB-20A8-5749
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
