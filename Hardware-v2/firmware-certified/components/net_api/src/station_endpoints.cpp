// uses-cert: stamp-file GOLD F80C-9567-6017-2E08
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

/// 503 with the reason why the saved list cannot be served, or nothing
/// when it is loaded.
// uses-cert: stamp GOLD 7F20-B988-F4FB-934B
std::optional<boot::HttpResponse> listStopOf(
    svc::StationListCondition condition)
{
    if (condition == svc::StationListCondition::Loaded) {
        return std::nullopt;
    }
    if (condition == svc::StationListCondition::NotLoaded) {
        return portFailureResponse(PortDomain::Tuner,
                                   PortFailure::Unavailable);
    }
    return boot::HttpResponse{boot::HttpStatus::ServiceUnavailable,
                              errorAnswer(tokens::kStationsUnreadable)};
}

/// The answer that stops a request before its body: the shared refusals,
/// then 503 while the saved list is not loaded.
// uses-cert: stamp GOLD 4A59-7D04-0DBD-B764
std::optional<boot::HttpResponse> stopOf(const boot::HttpRequest &request,
    const Route &route, const ICommandGate &gate,
    const svc::IStationStore &stations)
{
    if (auto refusal = refusalOf(request, route, gate)) {
        return refusal;
    }
    return listStopOf(stations.condition());
}

}  // namespace

// uses-cert: stamp GOLD 472D-4F7A-9074-3043
boot::HttpResponse StationsEndpoint::handle(const boot::HttpRequest &request)
{
    if (request.method == boot::HttpMethod::Post) {
        return save(request);
    }
    return read(request);
}

// uses-cert: stamp GOLD 46E6-D8C5-6FD6-D2A5
boot::HttpResponse StationsEndpoint::read(
    const boot::HttpRequest &request) const
{
    if (const auto stop =
            stopOf(request, kListRoute, gate_, stations_)) {
        return *stop;
    }
    return okResponse(serializeStations(stations_.list()));
}

// uses-cert: stamp GOLD DB79-4421-F337-D3E0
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

// uses-cert: stamp GOLD 4345-3664-2CEF-3F2D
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
    const auto removed = stations_.removeAt(*index);
    if (!removed) {
        return stationRefusal(StationChange::Edit, removed.error());
    }
    return okResponse(statusAnswer(tokens::kRemoved));
}

// uses-cert: stamp GOLD 62EA-1D8B-E823-4BCB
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
    const auto moved = stations_.reorder(move->from, move->to);
    if (!moved) {
        return stationRefusal(StationChange::Move, moved.error());
    }
    return okResponse(statusAnswer(tokens::kReordered));
}

}  // namespace api
