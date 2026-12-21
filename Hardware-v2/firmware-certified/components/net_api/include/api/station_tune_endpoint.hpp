// uses-cert: stamp-file GOLD 50B6-0A7E-BA70-C0E0
/// @file
/// The recall of a saved station.
#pragma once

#include <cstddef>

#include "api/command_gate.hpp"
#include "api/station_recall.hpp"
#include "api/tuner_control.hpp"
#include "boot/endpoint.hpp"
#include "svc/station_store_port.hpp"

namespace api {

/// POST /api/stations/tune with {"index":N}: tunes the station at that
/// position and, for a DAB station that names its programme, plays it. 200
/// {"status":"tuned"}; 400 for a bad body, 404 not_found past the end of the
/// list, 503 while the list is not loaded, 500 when the tuner fails (see
/// api/station_answers.hpp). A failed play leaves the tuner on the ensemble.
///
/// The one handler that calls its port twice, tune then play, each bounded
/// by kPortReplyTimeoutMs: at worst it takes twice that.
///
/// Unlike the legacy firmware it applies no audio profile and does not
/// remember the position as the last one recalled.
// uses-cert: stamp GOLD 90E3-CBDE-6416-89D3
class StationTuneEndpoint final : public boot::IEndpoint {
public:
    /// Uses the ports and the gate, which must outlive the endpoint.
    // uses-cert: stamp GOLD 7D86-25A8-D73B-22BD
    StationTuneEndpoint(svc::IStationStore &stations, ITunerControl &tuner,
        const ICommandGate &gate) noexcept
        : stations_(stations), tuner_(tuner), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest &request) override;

private:
    [[nodiscard]] boot::HttpResponse recall(svc::PresetIndex index);
    [[nodiscard]] std::expected<void, PortFailure> perform(
        const StationRecall &recall);

    svc::IStationStore &stations_;
    ITunerControl &tuner_;
    const ICommandGate &gate_;
};

}  // namespace api
