// uses-cert: stamp-file GOLD 9DB3-FD78-BC15-E0ED
/// @file
/// GET /api/system/version: which image runs and what the radio serves.
#pragma once

#include "api/command_gate.hpp"
#include "api/running_image.hpp"
#include "api/station_address.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// What the version route reads; everything outlives the endpoint.
// uses-cert: stamp GOLD 1717-885E-C17E-D1BA
struct VersionPorts {
    /// The running image.
    const IRunningImage& image;
    /// The address of the station.
    const IStationAddress& station;
    /// The command gate.
    const ICommandGate& gate;
};

/// Read-only. The features are those of the route tables the server
/// registers.
// uses-cert: stamp GOLD 3A01-0AC4-BD00-32BB
class VersionEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the ports.
    // uses-cert: stamp GOLD 1375-E9FA-0FDE-3CCD
    explicit VersionEndpoint(const VersionPorts& ports) noexcept
        : ports_(ports)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    VersionPorts ports_;
};

}  // namespace api
