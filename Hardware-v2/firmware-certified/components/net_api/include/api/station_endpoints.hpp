// uses-cert: stamp-file GOLD 9048-3678-45C5-4725
/// @file
/// The endpoints of the saved stations. A change the store refuses is
/// answered as api/station_answers.hpp says.
///
/// While the saved list is not loaded, every endpoint answers 503 to a
/// request the gate lets through: unavailable while it is not read yet,
/// stations_unreadable when it cannot be read (see the reset endpoint).
///
/// The legacy remove answered 404 to every error; here only NotFound is 404.
/// POST /api/stations/tune is not here yet: it needs the preset recall of the
/// services component.
#pragma once

#include "api/command_gate.hpp"
#include "boot/endpoint.hpp"
#include "svc/station_store_port.hpp"

namespace api {

/// GET /api/stations lists and changes nothing; POST saves one station.
// uses-cert: stamp GOLD CB37-646E-43A3-9598
class StationsEndpoint final : public boot::IEndpoint {
public:
    /// Uses the port and the gate, which must outlive the endpoint.
    // uses-cert: stamp GOLD 365C-B5FD-C7D9-FBFD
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
// uses-cert: stamp GOLD BAD5-4E7C-D24B-51E3
class StationRemoveEndpoint final : public boot::IEndpoint {
public:
    /// Uses the port and the gate, which must outlive the endpoint.
    // uses-cert: stamp GOLD 3657-F9ED-1320-3E17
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
// uses-cert: stamp GOLD 4559-61D3-6382-C512
class StationReorderEndpoint final : public boot::IEndpoint {
public:
    /// Uses the port and the gate, which must outlive the endpoint.
    // uses-cert: stamp GOLD 51D4-9AFE-9A41-134A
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
