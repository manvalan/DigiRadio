// uses-cert: stamp-file GOLD 22F1-86EA-C760-A7C4
/// @file
/// The explicit reset of a saved station list that cannot be read.
#pragma once

#include "api/command_gate.hpp"
#include "boot/endpoint.hpp"
#include "svc/station_store_port.hpp"

namespace api {

/// POST /api/stations/reset with {"confirm":"erase-stations"}: replaces an
/// unreadable list with an empty one. 400 invalid_json or not_confirmed
/// before the port is asked; the port's refusals as api/station_answers.hpp.
// uses-cert: stamp GOLD 06D8-BA7E-7836-5216
class StationsResetEndpoint final : public boot::IEndpoint {
public:
    /// Uses the port and the gate, which must outlive the endpoint.
    // uses-cert: stamp GOLD 0210-5360-1245-3814
    StationsResetEndpoint(svc::IStationReset &reset,
        const ICommandGate &gate) noexcept
        : reset_(reset), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest &request) override;

private:
    svc::IStationReset &reset_;
    const ICommandGate &gate_;
};

}  // namespace api
