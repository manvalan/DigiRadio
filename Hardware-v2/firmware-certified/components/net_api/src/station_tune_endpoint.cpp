// uses-cert: stamp-file GOLD E151-D3EB-BFC0-43CA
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

// uses-cert: stamp GOLD 09C0-665C-D658-8E34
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

// uses-cert: stamp GOLD FFB5-1375-8D7B-1E46
boot::HttpResponse StationTuneEndpoint::recall(svc::PresetIndex index)
{
    const auto stations = stations_.list();
    if (index.value() >= stations.size()) {
        return stationRefusal(StationChange::Edit,
                              svc::StationListError::NotFound);
    }
    // A copy: no reference into the list is held while the ports answer.
    const svc::Station station = stations[index.value()];
    if (const auto stop = listenStop(listen_, station.tuneTarget())) {
        return *stop;
    }
    return listenTo(station);
}

// uses-cert: stamp GOLD 9E09-1355-16F5-C83B
boot::HttpResponse StationTuneEndpoint::listenTo(const svc::Station &station)
{
    const auto done = recaller_.recall(station);
    if (!done) {
        return recallFailureResponse(done.error());
    }
    listenedOver(listen_);
    return okResponse(statusAnswer(tokens::kTuned));
}

}  // namespace api
