// uses-cert: stamp-file GOLD 816F-C891-7F64-0727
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
// uses-cert: stamp GOLD 17EE-6EAE-738E-571A
struct BatteryReadingPorts {
    /// The stored declaration.
    const power::IBatteryFitment& fitment;
    /// The last status of the power monitor.
    const power::PowerStatusCell& status;
    /// The command gate.
    const ICommandGate& gate;
};

/// Read-only; serializeBattery() describes the body.
// uses-cert: stamp GOLD 9C39-AF00-FE5F-484A
class BatteryReadingEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the ports.
    // uses-cert: stamp GOLD 623A-4711-005A-103A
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
