// uses-cert: stamp-file GOLD 53C6-C501-783C-CE9B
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
// uses-cert: stamp GOLD EEE3-4F0B-6565-5682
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
// uses-cert: stamp GOLD 8B97-E9B0-3382-456D
class BatteryFittedEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route of one value over the ports.
    // uses-cert: stamp GOLD B19F-E4D4-AF61-1380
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
