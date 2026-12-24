// uses-cert: stamp-file GOLD 9E0B-B905-3D4E-0880
/// @file
/// The endpoints of the saved stations. A change the store refuses is
/// answered as api/station_answers.hpp says.
///
/// While the saved list is not loaded, every endpoint answers 503 to a
/// request the gate lets through: unavailable while it is not read yet,
/// stations_unreadable when it cannot be read (see the reset endpoint).
///
/// The legacy remove answered 404 to every error; here only NotFound is 404.
/// POST /api/stations/tune is in api/station_tune_endpoint.hpp.
#pragma once

#include "api/command_gate.hpp"
#include "boot/endpoint.hpp"
#include "svc/station_store_port.hpp"

namespace api {

/// GET /api/stations lists and changes nothing; POST saves one station.
// uses-cert: stamp GOLD E64C-8B18-21AC-059A
class StationsEndpoint final : public boot::IEndpoint {
public:
    /// Uses the port and the gate, which must outlive the endpoint.
    // uses-cert: stamp GOLD 6437-B4B0-48C9-8835
    StationsEndpoint(svc::IStationStore &stations,
        const ICommandGate &gate) noexcept
        : stations_(stations), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest &request) override;

private:
    [[nodiscard]] boot::HttpResponse read(
        const boot::HttpRequest &request) const;
    [[nodiscard]] boot::HttpResponse save(const boot::HttpRequest &request);

    svc::IStationStore &stations_;
    const ICommandGate &gate_;
};

/// POST /api/stations/remove: deletes the station at a position.
// uses-cert: stamp GOLD E2B4-E174-A342-8F43
class StationRemoveEndpoint final : public boot::IEndpoint {
public:
    /// Uses the port and the gate, which must outlive the endpoint.
    // uses-cert: stamp GOLD 95C1-AB0B-CA1A-B72D
    StationRemoveEndpoint(svc::IStationStore &stations,
        const ICommandGate &gate) noexcept
        : stations_(stations), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest &request) override;

private:
    svc::IStationStore &stations_;
    const ICommandGate &gate_;
};

/// POST /api/stations/reorder: moves a station to another position.
// uses-cert: stamp GOLD D387-E211-7F1E-E301
class StationReorderEndpoint final : public boot::IEndpoint {
public:
    /// Uses the port and the gate, which must outlive the endpoint.
    // uses-cert: stamp GOLD 5020-4AA9-CD65-4D8E
    StationReorderEndpoint(svc::IStationStore &stations,
        const ICommandGate &gate) noexcept
        : stations_(stations), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest &request) override;

private:
    svc::IStationStore &stations_;
    const ICommandGate &gate_;
};

}  // namespace api
