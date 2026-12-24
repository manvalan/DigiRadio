// uses-cert: stamp-file GOLD FCD7-60CE-5D2C-40F6
/// @file
/// Seam between the endpoints and the command registry.
#pragma once

#include "commands/command_rules.hpp"

namespace api {

/// Decides whether a command of the app may run. Endpoints ask before they
/// reach their port.
// uses-cert: stamp GOLD 5D2E-E058-1C11-8F56
class ICommandGate {
public:
    /// Lets the concrete gate release its resources.
    virtual ~ICommandGate() = default;

    /// The answer for one command.
    [[nodiscard]] virtual commands::Verdict verdict(
        commands::CommandId id) const = 0;
};

/// The gate of the product: the command registry, on the HTTP channel.
// uses-cert: stamp GOLD 0601-FFBB-3884-ED43
class HttpCommandGate final : public ICommandGate {
public:
    /// What commands::allows says for Channel::Http.
    // uses-cert: stamp GOLD B3F5-1434-DC8B-5655
    [[nodiscard]] commands::Verdict verdict(
        commands::CommandId id) const override
    {
        return commands::allows(id, commands::Channel::Http);
    }
};

}  // namespace api
