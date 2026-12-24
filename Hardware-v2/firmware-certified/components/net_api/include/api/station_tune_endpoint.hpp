// uses-cert: stamp-file GOLD D280-AA04-90F9-B051
/// @file
/// The recall of a saved station.
#pragma once

#include <cstddef>

#include "api/command_gate.hpp"
#include "api/listen_answers.hpp"
#include "api/station_recaller.hpp"
#include "boot/endpoint.hpp"
#include "svc/station_store_port.hpp"

namespace api {

/// POST /api/stations/tune with {"index":N}: has the station at that
/// position recalled by StationRecaller. 200 {"status":"tuned"}; 400 for a
/// bad body, 404 not_found past the end of the list, 503 while the list is
/// not loaded or the tuner is not ready, 409 not_booted, 500 when the recall
/// fails (see api/station_answers.hpp). With the analog side off it powers
/// it on instead and answers 202 starting, or the refusal of
/// POST /api/analog/on: the radio then resumes the station.
///
/// As in the legacy firmware the recall tunes, plays, applies the saved audio
/// profile and remembers the station. Unlike it, the last station is kept as
/// its tune target, not as its position in the list.
// uses-cert: stamp GOLD D8F4-D0B0-D6C1-66F8
class StationTuneEndpoint final : public boot::IEndpoint {
public:
    /// Uses the ports, the recaller and the gate, which must outlive the
    /// endpoint.
    // uses-cert: stamp GOLD C6C7-68DC-55B5-2DF4
    StationTuneEndpoint(svc::IStationStore &stations,
        StationRecaller &recaller, const ICommandGate &gate,
        const ListenPorts &listen) noexcept
        : stations_(stations), recaller_(recaller), gate_(gate),
          listen_(listen)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest &request) override;

private:
    [[nodiscard]] boot::HttpResponse recall(svc::PresetIndex index);
    [[nodiscard]] boot::HttpResponse listenTo(const svc::Station &station);

    svc::IStationStore &stations_;
    StationRecaller &recaller_;
    const ICommandGate &gate_;
    ListenPorts listen_;
};

}  // namespace api
