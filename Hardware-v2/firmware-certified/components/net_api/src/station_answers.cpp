// uses-cert: stamp-file GOLD 6EC3-FB7D-9A82-F390
/// @file
/// The tables of the station errors: reason and statuses.

#include "api/station_answers.hpp"

#include <array>
#include <cstddef>
#include <string_view>
#include <variant>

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

/// The reason of a failed step, in the order of RecallStep.
constexpr auto kRecallReasons = std::to_array<std::string_view>({
    tokens::kTuneFailed,
    tokens::kTuneFailed,
    tokens::kAudioFailed,
    tokens::kStoreFailed,
});

static_assert(kRecallReasons.size() ==
                  static_cast<std::size_t>(RecallStep::Remember) + 1,
              "every recall step needs its reason");

/// A recall that could not be done.
// uses-cert: stamp GOLD C965-D014-351B-1265
boot::HttpResponse failedResponse(std::string_view reason)
{
    return boot::HttpResponse{HttpStatus::InternalError, errorAnswer(reason)};
}

/// A tune or a play that failed. A tuner that cannot be used now answers as
/// the tuner commands do: 503 unavailable or analog_off, 409 not_booted
/// (the app shows "radio not ready" for that pair) or busy.
// uses-cert: stamp GOLD 8E0A-57AE-1802-74ED
boot::HttpResponse tunerStepResponse(PortFailure failure,
                                     std::string_view reason)
{
    switch (failure) {
    case PortFailure::Unavailable:
    case PortFailure::AnalogOff:
    case PortFailure::NotBooted:
    case PortFailure::Busy:
        return portFailureResponse(PortDomain::Tuner, failure);
    case PortFailure::StoreFailed:
        return failedResponse(tokens::kStoreFailed);
    default:
        return failedResponse(reason);
    }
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

// uses-cert: stamp GOLD 9F42-5F78-DE2B-5DE8
boot::HttpResponse recallFailureResponse(RecallFailure failure)
{
    const std::string_view reason =
        kRecallReasons[static_cast<std::size_t>(failure.step)];
    const PortFailure *port = std::get_if<PortFailure>(&failure.cause);
    const bool tunerStep = failure.step == RecallStep::Tune ||
                           failure.step == RecallStep::Play;
    if (tunerStep && port != nullptr) {
        return tunerStepResponse(*port, reason);
    }
    return failedResponse(reason);
}

}  // namespace api
