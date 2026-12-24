// uses-cert: stamp-file GOLD C101-0629-561E-F69A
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
// uses-cert: stamp GOLD B167-53A1-5CED-946D
class StationsResetEndpoint final : public boot::IEndpoint {
public:
    /// Uses the port and the gate, which must outlive the endpoint.
    // uses-cert: stamp GOLD 42D5-C95F-441A-A71B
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
