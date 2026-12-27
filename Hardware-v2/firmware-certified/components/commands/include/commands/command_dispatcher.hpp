// uses-cert: stamp-file GOLD F335-F79C-43D4-A65C
/// @file
/// Turns a person's command or stored preference into command tokens.
#pragma once

#include <cstdint>
#include <optional>

#include "core/point.hpp"
#include "commands/command_rules.hpp"
#include "platform/explicit_command.hpp"
#include "platform/platform_error.hpp"
#include "power/i_analog_auto_policy.hpp"
#include "power/i_analog_control.hpp"
#include "power/i_analog_preference.hpp"
#include "power/i_battery_fitment.hpp"

namespace commands {

/// Why the composition asks to apply the stored preference.
enum class PresetReason : std::uint8_t {
    /// The boot finished and the delay elapsed.
    Boot,
    /// An alarm fired.
    Alarm,
};

/// The command layer: the only code that can create command tokens. The HTTP
/// and BLE front ends ask for a person's commands; the composition and the
/// alarms ask for the stored preference, which the policy must allow. It
/// keeps no state of its own.
// uses-cert: stamp GOLD 8006-7CD7-8720-98DE
class CommandDispatcher {
public:
    /// A dispatcher that stores nothing when a person switches off.
    CommandDispatcher() = default;

    /// Stores the preference Off in it when a person switches the analog
    /// domain off; it must outlive the dispatcher.
    // uses-cert: stamp GOLD D46F-F3FF-B0C5-1DBB
    explicit CommandDispatcher(power::IAnalogPreference& preference) noexcept
        : preference_{&preference}
    {
    }

    /// The token of a command that arrived on the channel, or nothing when
    /// the rule table does not allow it there.
    [[nodiscard]] std::optional<platform::ExplicitCommand> token(
        CommandId id, Channel channel) const noexcept;

    /// Runs AnalogOn or AnalogOff on the control. Any other command is
    /// BadArgument, and one the channel does not allow is Denied; neither
    /// touches the control. Otherwise the answer of the control is returned.
    /// A successful AnalogOff also stores the preference Off, when it is not
    /// already, so the radio stays off at the next start.
    [[nodiscard]] platform::PlatformStatus handleAnalog(
        CommandId id, Channel channel, power::IAnalogControl& control,
        core::Instant<core::ms> now) const;

    /// The analog off command of the low battery protection. It is not a
    /// person's: the pending boot preset stays. It can switch nothing on.
    [[nodiscard]] platform::PlatformStatus cutAnalogForBattery(
        power::IAnalogControl& control) const;

    /// The analog off command of the idle switch-off. It is not a person's,
    /// so the preference stays; the pending boot preset is over, so that it
    /// does not switch on again. It can switch nothing on.
    [[nodiscard]] platform::PlatformStatus cutAnalogForIdle(
        power::IAnalogControl& control) const;

    /// Runs AnalogAutoOn or AnalogAutoOff on the preference. Any other
    /// command is BadArgument, and one the channel does not allow is Denied;
    /// neither touches the preference. Otherwise its answer is returned.
    [[nodiscard]] platform::PlatformStatus handleAnalogAuto(
        CommandId id, Channel channel,
        power::IAnalogPreference& preference) const;

    /// Runs BatteryFittedSet on the fitment. Any other command is
    /// BadArgument, and one the channel does not allow is Denied; neither
    /// touches the fitment. Otherwise its answer is returned.
    [[nodiscard]] platform::PlatformStatus handleBatteryFitted(
        CommandId id, Channel channel, power::IBatteryFitment& fitment,
        power::BatteryFitted fitted) const;

    /// The token that applies the stored preference: from UserPreset or Alarm
    /// after the reason, and nothing unless the policy allows it now.
    [[nodiscard]] std::optional<platform::ExplicitCommand> presetToken(
        const power::IAnalogAutoPolicy& policy, PresetReason reason,
        core::Instant<core::ms> now) const;

    /// The token of an active alarm, the preset of the user, that powers
    /// the domain on whatever the stored preference: from Alarm, and nothing
    /// unless the policy allows the power-on of an alarm now. The same token
    /// switches that power-on off again.
    [[nodiscard]] std::optional<platform::ExplicitCommand> alarmPowerToken(
        const power::IAnalogAutoPolicy& policy,
        core::Instant<core::ms> now) const;

private:
    /// Stores the preference Off for this person's command, only on change.
    void keepOff(const platform::ExplicitCommand& command) const;

    /// Where the choice to stay off is kept; none without it.
    power::IAnalogPreference* preference_{nullptr};
};

}  // namespace commands
