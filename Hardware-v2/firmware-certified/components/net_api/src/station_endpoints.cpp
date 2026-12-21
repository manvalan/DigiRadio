// uses-cert: stamp-file GOLD 4729-F2C2-7E81-A53E
/// @file
/// The saved stations: gate, loaded list, body, one call of the store, answer.

#include "api/station_endpoints.hpp"

#include <array>
#include <cstddef>
#include <optional>
#include <string_view>
#include <utility>

#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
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

/// Reasons of the store errors, in the order of svc::StationListError.
constexpr auto kStoreReasons = std::to_array<std::string_view>(
    {tokens::kFull, tokens::kDuplicate, tokens::kSlotInUse,
     tokens::kNotFound, tokens::kPersistFailed});

/// The answer to a change the store refused.
// uses-cert: stamp GOLD C059-1BA6-66D4-9080
boot::HttpResponse storeRefusal(boot::HttpStatus status,
                                svc::StationListError error)
{
    return boot::HttpResponse{
        status,
        errorAnswer(kStoreReasons[static_cast<std::size_t>(error)])};
}

/// Status of a refused add or remove.
// uses-cert: stamp GOLD 7F06-2F56-3AF5-7FDD
boot::HttpStatus statusOf(svc::StationListError error)
{
    return error == svc::StationListError::NotFound
               ? boot::HttpStatus::NotFound
               : boot::HttpStatus::Conflict;
}

/// The answer that stops a request before its body: the shared refusals,
/// then 503 while the saved list is not read.
// uses-cert: stamp GOLD 9573-2DBB-EF3E-0AF8
std::optional<boot::HttpResponse> stopOf(const boot::HttpRequest &request,
    const Route &route, const ICommandGate &gate,
    const svc::IStationStore &stations)
{
    if (auto refusal = refusalOf(request, route, gate)) {
        return refusal;
    }
    if (!stations.loaded()) {
        return portFailureResponse(PortDomain::Tuner,
                                   PortFailure::Unavailable);
    }
    return std::nullopt;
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

// uses-cert: stamp GOLD 0CC7-AA8F-C6E3-C84D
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
        return storeRefusal(statusOf(added.error()), added.error());
    }
    return okResponse(statusAnswer(tokens::kSaved));
}

// uses-cert: stamp GOLD D061-FE6F-A6E6-0F33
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
        return storeRefusal(statusOf(removed.error()), removed.error());
    }
    return okResponse(statusAnswer(tokens::kRemoved));
}

// uses-cert: stamp GOLD 37D1-445B-93F1-35EE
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
        // The legacy firmware answers 409 here, not_found included.
        return storeRefusal(boot::HttpStatus::Conflict, moved.error());
    }
    return okResponse(statusAnswer(tokens::kReordered));
}

}  // namespace api
