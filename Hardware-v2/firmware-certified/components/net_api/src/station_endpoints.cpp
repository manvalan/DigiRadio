// uses-cert: stamp-file GOLD C5BC-E8CF-33B8-ECCF
/// @file
/// The saved stations: gate, body, one call of the store, answer.

#include "api/station_endpoints.hpp"

#include <array>
#include <cstddef>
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

}  // namespace

// uses-cert: stamp GOLD 472D-4F7A-9074-3043
boot::HttpResponse StationsEndpoint::handle(const boot::HttpRequest &request)
{
    if (request.method == boot::HttpMethod::Post) {
        return save(request);
    }
    return read(request);
}

// uses-cert: stamp GOLD 5253-2437-A8F3-9938
boot::HttpResponse StationsEndpoint::read(
    const boot::HttpRequest &request) const
{
    if (const auto refusal = refusalOf(request, kListRoute, gate_)) {
        return *refusal;
    }
    return okResponse(serializeStations(stations_.list()));
}

// uses-cert: stamp GOLD 3C61-6709-A4A7-7D6B
boot::HttpResponse StationsEndpoint::save(const boot::HttpRequest &request)
{
    if (const auto refusal = refusalOf(request, kChangeRoute, gate_)) {
        return *refusal;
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

// uses-cert: stamp GOLD 3181-80EF-22E7-2263
boot::HttpResponse StationRemoveEndpoint::handle(
    const boot::HttpRequest &request)
{
    if (const auto refusal = refusalOf(request, kChangeRoute, gate_)) {
        return *refusal;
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

// uses-cert: stamp GOLD 4218-71D2-9BE6-2926
boot::HttpResponse StationReorderEndpoint::handle(
    const boot::HttpRequest &request)
{
    if (const auto refusal = refusalOf(request, kChangeRoute, gate_)) {
        return *refusal;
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
