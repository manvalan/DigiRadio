// uses-cert: stamp-file GOLD CB1E-D8E2-8C8B-2B1E
/// @file
/// Turns a person's command into the calls only a command may make.
#pragma once

#include <cstdint>
#include <optional>

#include "commands/command_rules.hpp"
#include "platform/explicit_command.hpp"
#include "platform/platform_error.hpp"
#include "power/i_analog_control.hpp"

namespace commands {

/// The command layer: the only code that can create command tokens. Callers
/// are the HTTP and BLE front ends, never boot or a timer. It keeps no state.
// uses-cert: stamp GOLD A5E9-E88E-5B76-112F
class CommandDispatcher {
public:
    /// The token of a command that arrived on the channel, or nothing when
    /// the rule table does not allow it there.
    [[nodiscard]] std::optional<platform::ExplicitCommand> token(
        CommandId id, Channel channel) const noexcept;

    /// Runs AnalogOn or AnalogOff on the control. Any other command is
    /// BadArgument, and one the channel does not allow is Denied; neither
    /// touches the control. Otherwise the answer of the control is returned.
    [[nodiscard]] platform::PlatformStatus handleAnalog(
        CommandId id, Channel channel, power::IAnalogControl& control,
        std::uint32_t nowMs) const;
};

}  // namespace commands
