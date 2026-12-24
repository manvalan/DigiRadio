// uses-cert: stamp-file GOLD E443-2FBA-2999-F43B
/// @file
/// GET /api/system/battery: the gauge and the charger as the power monitor
/// read them last. It never touches the bus.
#pragma once

#include "api/command_gate.hpp"
#include "boot/endpoint.hpp"
#include "power/i_battery_fitment.hpp"
#include "power/power_status_cell.hpp"

namespace api {

/// What the battery reading reads; everything outlives the endpoint.
// uses-cert: stamp GOLD ACB0-2D8D-59ED-6FB0
struct BatteryReadingPorts {
    /// The stored declaration.
    const power::IBatteryFitment& fitment;
    /// The last status of the power monitor.
    const power::PowerStatusCell& status;
    /// The command gate.
    const ICommandGate& gate;
};

/// Read-only; serializeBattery() describes the body.
// uses-cert: stamp GOLD D08D-6BFA-AD50-16E1
class BatteryReadingEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the ports.
    // uses-cert: stamp GOLD 9222-C357-91DE-0583
    explicit BatteryReadingEndpoint(const BatteryReadingPorts& ports) noexcept
        : ports_(ports)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    BatteryReadingPorts ports_;
};

}  // namespace api
