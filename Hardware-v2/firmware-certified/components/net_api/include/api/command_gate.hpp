// uses-cert: stamp-file GOLD 4349-D7B0-B082-259A
/// @file
/// Seam between the endpoints and the command registry.
#pragma once

#include "commands/command_rules.hpp"

namespace api {

/// Decides whether a command of the app may run. Endpoints ask before they
/// reach their port.
// uses-cert: stamp GOLD 28BC-F4C8-5D96-05E4
class ICommandGate {
public:
    /// Lets the concrete gate release its resources.
    virtual ~ICommandGate() = default;

    /// The answer for one command.
    [[nodiscard]] virtual commands::Verdict verdict(
        commands::CommandId id) const = 0;
};

/// The gate of the product: the command registry, on the HTTP channel.
// uses-cert: stamp GOLD 776F-6CFC-36B3-1599
class HttpCommandGate final : public ICommandGate {
public:
    /// What commands::allows says for Channel::Http.
    // uses-cert: stamp GOLD 639A-CDEA-E09C-2392
    [[nodiscard]] commands::Verdict verdict(
        commands::CommandId id) const override
    {
        return commands::allows(id, commands::Channel::Http);
    }
};

}  // namespace api
