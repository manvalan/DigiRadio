// uses-cert: stamp-file GOLD C402-6189-D999-A0B7
/// @file
/// The one table of the store errors: reason and statuses.

#include "api/station_answers.hpp"

#include <array>
#include <cstddef>
#include <string_view>

#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/status_answers.hpp"

namespace api {

namespace {

using boot::HttpStatus;

/// Reason and statuses of one store error.
// uses-cert: stamp GOLD E465-F508-1BE9-CC80
struct StoreRow {
    std::string_view reason;
    HttpStatus edited;
    HttpStatus moved;
};

/// The rows, in the order of svc::StationListError.
constexpr auto kStoreRows = std::to_array<StoreRow>({
    {tokens::kFull, HttpStatus::Conflict, HttpStatus::Conflict},
    {tokens::kDuplicate, HttpStatus::Conflict, HttpStatus::Conflict},
    {tokens::kSlotInUse, HttpStatus::Conflict, HttpStatus::Conflict},
    // The legacy firmware answers 409 to a move, not_found included.
    {tokens::kNotFound, HttpStatus::NotFound, HttpStatus::Conflict},
    {tokens::kPersistFailed, HttpStatus::Conflict, HttpStatus::Conflict},
    {tokens::kNotConfirmed, HttpStatus::BadRequest, HttpStatus::BadRequest},
    {tokens::kNotUnreadable, HttpStatus::Conflict, HttpStatus::Conflict},
});

static_assert(kStoreRows.size() ==
                  static_cast<std::size_t>(
                      svc::StationListError::NotUnreadable) + 1,
              "every store error needs its row");

/// The answer of a tuner that cannot be used yet: the reason of the port
/// failure table, always 503.
// uses-cert: stamp GOLD 4DC0-64C4-63BA-D58D
boot::HttpResponse notReadyResponse(PortFailure failure)
{
    auto answer = portFailureResponse(PortDomain::TunerStatus, failure);
    answer.status = HttpStatus::ServiceUnavailable;
    return answer;
}

/// A recall the tuner or the store could not do.
// uses-cert: stamp GOLD C965-D014-351B-1265
boot::HttpResponse failedResponse(std::string_view reason)
{
    return boot::HttpResponse{HttpStatus::InternalError, errorAnswer(reason)};
}

}  // namespace

// uses-cert: stamp GOLD 0207-89F5-CC44-03D4
boot::HttpResponse stationRefusal(StationChange change,
                                  svc::StationListError error)
{
    const StoreRow &row = kStoreRows[static_cast<std::size_t>(error)];
    const HttpStatus status =
        change == StationChange::Move ? row.moved : row.edited;
    return boot::HttpResponse{status, errorAnswer(row.reason)};
}

// uses-cert: stamp GOLD 3EEB-EFA6-9728-9DC8
std::optional<boot::HttpResponse> stationListStop(
    svc::StationListCondition condition)
{
    if (condition == svc::StationListCondition::Loaded) {
        return std::nullopt;
    }
    if (condition == svc::StationListCondition::NotLoaded) {
        return portFailureResponse(PortDomain::Tuner,
                                   PortFailure::Unavailable);
    }
    return boot::HttpResponse{HttpStatus::ServiceUnavailable,
                              errorAnswer(tokens::kStationsUnreadable)};
}

// uses-cert: stamp GOLD 45B3-A546-A561-3DC5
boot::HttpResponse recallFailureResponse(RecallFailure failure)
{
    switch (failure) {
    case RecallFailure::TunerUnavailable:
        return notReadyResponse(PortFailure::Unavailable);
    case RecallFailure::AnalogOff:
        return notReadyResponse(PortFailure::AnalogOff);
    case RecallFailure::NotBooted:
        return notReadyResponse(PortFailure::NotBooted);
    case RecallFailure::StoreFailed:
        return failedResponse(tokens::kStoreFailed);
    default:
        return failedResponse(tokens::kTuneFailed);
    }
}

}  // namespace api
