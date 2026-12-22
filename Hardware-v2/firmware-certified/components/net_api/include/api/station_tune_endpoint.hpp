// uses-cert: stamp-file GOLD D7DC-3927-EB6C-FCF6
/// @file
/// The recall of a saved station.
#pragma once

#include <cstddef>

#include "api/command_gate.hpp"
#include "api/station_recaller.hpp"
#include "boot/endpoint.hpp"
#include "svc/station_store_port.hpp"

namespace api {

/// POST /api/stations/tune with {"index":N}: has the station at that
/// position recalled by StationRecaller. 200 {"status":"tuned"}; 400 for a
/// bad body, 404 not_found past the end of the list, 503 while the list is
/// not loaded or the tuner is not ready, 500 when the recall fails (see
/// api/station_answers.hpp).
///
/// Unlike the legacy firmware it applies no audio profile and does not
/// remember the position as the last one recalled.
// uses-cert: stamp GOLD 2484-486D-7C3C-08C0
class StationTuneEndpoint final : public boot::IEndpoint {
public:
    /// Uses the port, the recaller and the gate, which must outlive the
    /// endpoint.
    // uses-cert: stamp GOLD F770-9CCF-B0C5-9F48
    StationTuneEndpoint(svc::IStationStore &stations,
        StationRecaller &recaller, const ICommandGate &gate) noexcept
        : stations_(stations), recaller_(recaller), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest &request) override;

private:
    [[nodiscard]] boot::HttpResponse recall(svc::PresetIndex index);

    svc::IStationStore &stations_;
    StationRecaller &recaller_;
    const ICommandGate &gate_;
};

}  // namespace api
