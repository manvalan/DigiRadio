// uses-cert: stamp-file GOLD B3E5-9EF6-273D-E0A2
/// @file
/// The one translation of the refusals of /api/alarms to the wire.

#include "api/alarm_table_fault.hpp"

#include <algorithm>
#include <array>
#include <string_view>

#include "api/alarm_table_constants.hpp"
#include "api/json_keys.hpp"
#include "api/status_answers.hpp"

namespace api {

namespace {

using boot::HttpStatus;
using svc::AlarmError;
using svc::AlarmTableError;

/// One refusal and what the app reads of it.
// uses-cert: stamp GOLD D748-AD91-2B7D-6AA7
struct FaultRow {
    AlarmTableFault fault;
    HttpStatus status;
    std::string_view token;
};

/// A row the radio does not take: 400 invalid_alarms.
// uses-cert: stamp GOLD 3A90-E8C6-B405-F5AD
constexpr FaultRow invalid(AlarmTableFault fault)
{
    return {fault, HttpStatus::BadRequest, alarm_tokens::kInvalidAlarms};
}

/// Every refusal of the route. A missing or untunable station and a
/// preset outside the list are rows like any other bad value.
const auto kFaultRows = std::to_array<FaultRow>({
    invalid(AlarmError::BadHour),
    invalid(AlarmError::BadMinute),
    invalid(AlarmError::BadDays),
    invalid(AlarmError::MissingStation),
    invalid(AlarmError::BadStation),
    invalid(AlarmError::BadVolume),
    invalid(AlarmError::BadDuration),
    invalid(AlarmError::BadFadeIn),
    invalid(AlarmTableError::BadPreset),
    invalid(AlarmTableError::StationGone),
    invalid(AlarmTableError::WebNotAvailable),
    invalid(AlarmTableError::TooMany),
    {AlarmTableError::ListNotLoaded, HttpStatus::ServiceUnavailable,
     alarm_tokens::kStationsNotLoaded},
    {AlarmRequestFault::EmptyBody, HttpStatus::BadRequest,
     tokens::kEmptyBody},
    invalid(AlarmRequestFault::Unreadable),
    {AlarmRequestFault::Changed, HttpStatus::Conflict,
     alarm_tokens::kAlarmsChanged},
    {AlarmRequestFault::PersistFailed, HttpStatus::ServiceUnavailable,
     tokens::kPersistFailed},
});

}  // namespace

// uses-cert: stamp GOLD 4AA5-690D-5778-C676
boot::HttpResponse alarmFaultResponse(const AlarmTableFault& fault)
{
    const auto row = std::ranges::find(kFaultRows, fault,
                                       &FaultRow::fault);
    // Every fault has its row; the end only guards a table left short.
    const FaultRow found = row == kFaultRows.end()
                                ? invalid(AlarmRequestFault::Unreadable)
                                : *row;
    return {found.status, legacyErrorAnswer(found.token)};
}

}  // namespace api
