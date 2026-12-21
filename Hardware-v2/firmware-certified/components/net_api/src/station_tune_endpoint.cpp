// uses-cert: stamp-file GOLD F1C9-33EC-254F-C3DC
/// @file
/// The recall: gate, loaded list, body, tune, play, answer.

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

// uses-cert: stamp GOLD 9CA8-5350-C866-5F46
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

// uses-cert: stamp GOLD 6C4F-5AD1-4E16-1ADF
boot::HttpResponse StationTuneEndpoint::recall(svc::PresetIndex index)
{
    const auto &stations = stations_.list();
    if (index.value() >= stations.size()) {
        return stationRefusal(StationChange::Edit,
                              svc::StationListError::NotFound);
    }
    const auto done = perform(recallOf(stations[index.value()].tuneTarget()));
    if (!done) {
        return recallFailureResponse(done.error());
    }
    return okResponse(statusAnswer(tokens::kTuned));
}

// uses-cert: stamp GOLD 314E-ED8D-D213-F78E
std::expected<void, PortFailure> StationTuneEndpoint::perform(
    const StationRecall &recall)
{
    const auto tuned = tuner_.tune(recall.tune);
    if (!tuned) {
        return std::unexpected(tuned.error());
    }
    if (!recall.play) {
        return {};
    }
    return tuner_.play(*recall.play);
}

}  // namespace api
