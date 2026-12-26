// uses-cert: stamp-file GOLD 4BA5-57C6-8627-79F5
/// @file
/// The one translation of the refusals of /api/alarms to the wire.

#include "api/alarm_table_fault.hpp"

#include <variant>
#include <string_view>

#include "api/alarm_table_constants.hpp"
#include "api/json_keys.hpp"
#include "api/status_answers.hpp"

namespace api {

namespace {

using boot::HttpStatus;
using svc::AlarmError;
using svc::AlarmTableError;

/// What the app reads of one refusal.
// uses-cert: stamp GOLD 51E3-557B-CAC8-6D68
struct FaultAnswer {
    HttpStatus status;
    std::string_view token;
};

/// A row the radio does not take.
constexpr FaultAnswer kInvalid{HttpStatus::BadRequest,
                               alarm_tokens::kInvalidAlarms};

/// Every bad value of an alarm, a missing or untunable station included.
// uses-cert: stamp GOLD 7CD1-FA24-3684-8250
FaultAnswer answerOf(AlarmError /*error*/) { return kInvalid; }

/// A preset outside the list is a bad value; a list not loaded is not the
/// request's fault. No default: a new value must get its answer here.
// uses-cert: stamp GOLD A5E7-1D4D-A0F9-34A3
FaultAnswer answerOf(AlarmTableError error)
{
    switch (error) {
    case AlarmTableError::BadPreset:
    case AlarmTableError::StationGone:
    case AlarmTableError::WebNotAvailable:
    case AlarmTableError::TooMany:
        return kInvalid;
    case AlarmTableError::ListNotLoaded:
        return {HttpStatus::ServiceUnavailable,
                alarm_tokens::kStationsNotLoaded};
    }
    return kInvalid;
}

/// The faults of the request itself. No default, as above.
// uses-cert: stamp GOLD C020-99CE-AC50-A7B9
FaultAnswer answerOf(AlarmRequestFault fault)
{
    switch (fault) {
    case AlarmRequestFault::EmptyBody:
        return {HttpStatus::BadRequest, tokens::kEmptyBody};
    case AlarmRequestFault::Unreadable:
        return kInvalid;
    case AlarmRequestFault::Changed:
        return {HttpStatus::Conflict, alarm_tokens::kAlarmsChanged};
    case AlarmRequestFault::PersistFailed:
        return {HttpStatus::ServiceUnavailable, tokens::kPersistFailed};
    }
    return kInvalid;
}

}  // namespace

// uses-cert: stamp GOLD 49FA-7417-990B-17FD
boot::HttpResponse alarmFaultResponse(const AlarmTableFault& fault)
{
    // Every alternative has its own answerOf: a new one does not compile.
    const FaultAnswer found = std::visit(
        [](const auto& alternative) { return answerOf(alternative); }, fault);
    return {found.status, legacyErrorAnswer(found.token)};
}

}  // namespace api
