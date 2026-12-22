// uses-cert: stamp-file GOLD 038A-99C8-63C8-DB03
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

// uses-cert: stamp GOLD 5DF5-A8B5-5FE5-12C0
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
    return recall(*index);
}

// uses-cert: stamp GOLD 77B3-5766-D328-F491
boot::HttpResponse StationTuneEndpoint::recall(std::size_t index)
{
    const auto &stations = stations_.list();
    if (index >= stations.size()) {
        return stationRefusal(StationChange::Edit,
                              svc::StationListError::NotFound);
    }
    // A copy: no reference into the list is held while the tuner answers.
    const svc::Station station = stations[index];
    const auto done = recaller_.recall(station);
    if (!done) {
        return recallFailureResponse(done.error());
    }
    return okResponse(statusAnswer(tokens::kTuned));
}

}  // namespace api
