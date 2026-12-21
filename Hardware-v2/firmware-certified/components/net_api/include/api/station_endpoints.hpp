// uses-cert: stamp-file GOLD A3CC-B2FB-175B-24F7
/// @file
/// The endpoints of the saved stations. Errors of the store, as the legacy
/// firmware answers them unless noted:
///
///     error          add  remove  reorder  reason
///     Full           409  409     409      full
///     Duplicate      409  409     409      duplicate
///     SlotInUse      409  409     409      slot_in_use
///     NotFound       404  404     409      not_found
///     PersistFailed  409  409     409      persist_failed
///
/// While the saved list is not read, every endpoint answers 503 with
/// unavailable to a request the gate lets through.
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
// uses-cert: stamp GOLD 1E6F-59A5-E82F-BC4C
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
// uses-cert: stamp GOLD E3E1-2300-B5BD-2605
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
// uses-cert: stamp GOLD BCA0-A030-E40F-3196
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
