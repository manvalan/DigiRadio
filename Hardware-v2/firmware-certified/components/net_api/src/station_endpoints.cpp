// uses-cert: stamp-file GOLD 8A6C-602C-40F9-A7BD
/// @file
/// The saved stations: gate, loaded list, body, one call of the store, answer.

#include "api/station_endpoints.hpp"

#include <cstddef>
#include <optional>
#include <utility>

#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/station_answers.hpp"
#include "api/station_codec.hpp"
#include "api/status_answers.hpp"

namespace api {

namespace {

/// What the list serves.
constexpr Route kListRoute{boot::HttpMethod::Get,
    commands::CommandId::StationsRead};

/// What the three changes serve.
constexpr Route kChangeRoute{boot::HttpMethod::Post,
    commands::CommandId::StationsWrite};

/// The answer that stops a request before its body: the shared refusals,
/// then 503 while the saved list is not loaded.
// uses-cert: stamp GOLD 481B-BC22-38CB-F148
std::optional<boot::HttpResponse> stopOf(const boot::HttpRequest &request,
    const Route &route, const ICommandGate &gate,
    const svc::IStationStore &stations)
{
    if (auto refusal = refusalOf(request, route, gate)) {
        return refusal;
    }
    return stationListStop(stations.condition());
}

}  // namespace

// uses-cert: stamp GOLD C6F8-E135-6C91-E9E7
boot::HttpResponse StationsEndpoint::handle(const boot::HttpRequest &request)
{
    if (request.method == boot::HttpMethod::Post) {
        return save(request);
    }
    return read(request);
}

// uses-cert: stamp GOLD 804B-1BA3-7702-797F
boot::HttpResponse StationsEndpoint::read(
    const boot::HttpRequest &request) const
{
    if (const auto stop =
            stopOf(request, kListRoute, gate_, stations_)) {
        return *stop;
    }
    return okResponse(serializeStations(stations_.list()));
}

// uses-cert: stamp GOLD E071-8374-86F2-CF4E
boot::HttpResponse StationsEndpoint::save(const boot::HttpRequest &request)
{
    if (const auto stop =
            stopOf(request, kChangeRoute, gate_, stations_)) {
        return *stop;
    }
    auto station = parseStation(request.body);
    if (!station) {
        return requestErrorResponse(BodyRule::AlwaysMissingField,
                                    station.error());
    }
    const auto added = stations_.add(std::move(*station));
    if (!added) {
        return stationRefusal(StationChange::Edit, added.error());
    }
    return okResponse(statusAnswer(tokens::kSaved));
}

// uses-cert: stamp GOLD 2CDF-D024-F095-EDBA
boot::HttpResponse StationRemoveEndpoint::handle(
    const boot::HttpRequest &request)
{
    if (const auto stop =
            stopOf(request, kChangeRoute, gate_, stations_)) {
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
    const auto removed = stations_.removeAt(**index);
    if (!removed) {
        return stationRefusal(StationChange::Edit, removed.error());
    }
    return okResponse(statusAnswer(tokens::kRemoved));
}

// uses-cert: stamp GOLD 986C-3783-555C-27BA
boot::HttpResponse StationReorderEndpoint::handle(
    const boot::HttpRequest &request)
{
    if (const auto stop =
            stopOf(request, kChangeRoute, gate_, stations_)) {
        return *stop;
    }
    const auto move = parseStationMove(request.body);
    if (!move) {
        return requestErrorResponse(BodyRule::AlwaysMissingField,
                                    move.error());
    }
    if (!*move) {
        return stationRefusal(StationChange::Move,
                              svc::StationListError::NotFound);
    }
    const auto moved = stations_.reorder((*move)->from, (*move)->to);
    if (!moved) {
        return stationRefusal(StationChange::Move, moved.error());
    }
    return okResponse(statusAnswer(tokens::kReordered));
}

}  // namespace api
