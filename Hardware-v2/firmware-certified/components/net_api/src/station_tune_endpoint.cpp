// uses-cert: stamp-file GOLD 227F-FE27-C64B-BC95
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

// uses-cert: stamp GOLD C242-1908-EEFD-BC6A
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

// uses-cert: stamp GOLD A1E7-E998-415F-D9C5
boot::HttpResponse StationTuneEndpoint::recall(std::size_t index)
{
    const auto &stations = stations_.list();
    if (index >= stations.size()) {
        return stationRefusal(StationChange::Edit,
                              svc::StationListError::NotFound);
    }
    const auto done = perform(recallOf(stations[index].tuneTarget()));
    if (!done) {
        return recallFailureResponse(done.error());
    }
    return okResponse(statusAnswer(tokens::kTuned));
}

// uses-cert: stamp GOLD 1C8A-B79B-2D7D-63BB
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
