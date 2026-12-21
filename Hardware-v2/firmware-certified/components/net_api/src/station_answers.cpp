// uses-cert: stamp-file GOLD C5F7-845B-3648-9187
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

/// The reason of a failed recall, in the order of PortFailure. The legacy
/// firmware knows only that the tune failed, or the store.
constexpr auto kRecallReasons = std::to_array<std::string_view>(
    {tokens::kTuneFailed, tokens::kTuneFailed, tokens::kTuneFailed,
     tokens::kTuneFailed, tokens::kTuneFailed, tokens::kTuneFailed,
     tokens::kStoreFailed});

static_assert(kRecallReasons.size() ==
                  static_cast<std::size_t>(PortFailure::StoreFailed) + 1,
              "every port failure needs its reason");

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

// uses-cert: stamp GOLD 8CAA-9810-9876-6237
boot::HttpResponse recallFailureResponse(PortFailure failure)
{
    const auto reason = kRecallReasons[static_cast<std::size_t>(failure)];
    return boot::HttpResponse{HttpStatus::InternalError, errorAnswer(reason)};
}

}  // namespace api
