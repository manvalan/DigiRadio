// uses-cert: stamp-file GOLD B0A2-29AD-D31B-B237
/// @file
/// The request: gate, loaded list, body, recall (tune, play, profile, last
/// station), answer.

#include "api/station_tune_endpoint.hpp"

#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/station_answers.hpp"
#include "api/station_codec.hpp"
#include "api/status_answers.hpp"

namespace api {

namespace {

/// What the recall serves: it commands the radio and changes no station.
constexpr Route kTuneRoute{boot::HttpMethod::Post,
    commands::CommandId::RadioControl};

}  // namespace

// uses-cert: stamp GOLD 6C28-29FA-EF48-41F3
boot::HttpResponse StationTuneEndpoint::handle(
    const boot::HttpRequest &request)
{
    if (const auto refusal = refusalOf(request, kTuneRoute, gate_)) {
        return *refusal;
    }
    if (const auto stop = stationListStop(stations_.condition())) {
        return *stop;
    }
    const auto index = parseStationIndex(request.body);
    if (!index) {
        return requestErrorResponse(BodyRule::AlwaysMissingField,
                                    index.error());
    }
    if (!*index) {
        return stationRefusal(StationChange::Edit,
                              svc::StationListError::NotFound);
    }
    return recall(**index);
}

// uses-cert: stamp GOLD D88A-1D47-7F04-A189
boot::HttpResponse StationTuneEndpoint::recall(svc::PresetIndex index)
{
    const auto stations = stations_.list();
    if (index.value() >= stations.size()) {
        return stationRefusal(StationChange::Edit,
                              svc::StationListError::NotFound);
    }
    // A copy: no reference into the list is held while the ports answer.
    const svc::Station station = stations[index.value()];
    const auto done = recaller_.recall(station);
    if (!done) {
        return recallFailureResponse(done.error());
    }
    return okResponse(statusAnswer(tokens::kTuned));
}

}  // namespace api
