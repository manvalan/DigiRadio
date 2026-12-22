// uses-cert: stamp-file GOLD 067D-B30F-3381-86CD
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
/// not loaded or the tuner is not ready, 409 not_booted, 500 when the recall
/// fails (see api/station_answers.hpp).
///
/// As in the legacy firmware the recall tunes, plays, applies the saved audio
/// profile and remembers the station. Unlike it, the last station is kept as
/// its tune target, not as its position in the list.
// uses-cert: stamp GOLD FE44-D48B-E900-DE88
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
