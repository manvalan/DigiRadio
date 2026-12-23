// uses-cert: stamp-file GOLD 6A42-0205-7FFE-6FDB
/// @file
/// POST /api/battery/fitted/yes and no: the person's declaration that a
/// battery is on the board.
#pragma once

#include "api/command_gate.hpp"
#include "boot/endpoint.hpp"
#include "commands/command_dispatcher.hpp"
#include "power/i_battery_fitment.hpp"

namespace api {

/// What the battery routes use; everything outlives the endpoints.
// uses-cert: stamp GOLD 3858-1FDD-DEC4-BF8C
struct BatteryPorts {
    /// The command layer.
    const commands::CommandDispatcher& dispatcher;
    /// The stored declaration.
    power::IBatteryFitment& fitment;
    /// The command gate.
    const ICommandGate& gate;
};

/// The body is not read. Success answers {"status":"yes"} or "no", the
/// declaration now in force; failures answer as the analog routes do.
// uses-cert: stamp GOLD 7C2D-6B74-174C-B105
class BatteryFittedEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route of one value over the ports.
    // uses-cert: stamp GOLD AD2C-3B05-9BEC-1EB6
    BatteryFittedEndpoint(const BatteryPorts& ports,
                          power::BatteryFitted wanted) noexcept
        : ports_(ports), wanted_(wanted)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    BatteryPorts ports_;
    power::BatteryFitted wanted_;
};

}  // namespace api
