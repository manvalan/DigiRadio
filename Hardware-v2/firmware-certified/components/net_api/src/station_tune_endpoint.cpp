// uses-cert: stamp-file GOLD 8490-B16B-C7A8-77ED
/// @file
/// The recall: gate, loaded list, body, recall, answer.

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

// uses-cert: stamp GOLD 4642-4427-814C-B332
boot::HttpResponse StationTuneEndpoint::recall(svc::PresetIndex index)
{
    const auto &stations = stations_.list();
    if (index.value() >= stations.size()) {
        return stationRefusal(StationChange::Edit,
                              svc::StationListError::NotFound);
    }
    // A copy: no reference into the list is held while the tuner answers.
    const svc::Station station = stations[index.value()];
    const auto done = recaller_.recall(station);
    if (!done) {
        return recallFailureResponse(done.error());
    }
    return okResponse(statusAnswer(tokens::kTuned));
}

}  // namespace api
