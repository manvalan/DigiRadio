// uses-cert: stamp-file GOLD 549D-BA99-BB9A-A9E9
/// @file
/// Why a request on /api/alarms is refused, and how the refusal is told.
#pragma once

#include <cstdint>
#include <variant>

#include "boot/http_types.hpp"
#include "svc/alarm_table_error.hpp"
#include "svc/alarm_types.hpp"

namespace api {

/// Why a request on the alarm table fails apart from the alarm types.
enum class AlarmRequestFault : std::uint8_t {
    /// The PUT has no body.
    EmptyBody,
    /// The body is not the JSON of a table: unreadable text, a member of
    /// another type, a word the contract does not have.
    Unreadable,
    /// The revision the PUT names is not the current one.
    Changed,
    /// The store could not save the table, which stays as it was.
    PersistFailed,
};

/// Every reason a request on the alarm table is refused: a value of an
/// alarm, a row against the station list, or the request itself.
using AlarmTableFault =
    std::variant<svc::AlarmError, svc::AlarmTableError, AlarmRequestFault>;

/// The answer of a refusal, {"error":token}, from the one table of the
/// route (contract 6.1):
///
///     fault                              status  token
///     every AlarmError (MissingStation,
///       BadStation and the values)       400     invalid_alarms
///     BadPreset, StationGone,
///       WebNotAvailable, TooMany         400     invalid_alarms
///     ListNotLoaded                      503     stations_not_loaded
///     EmptyBody                          400     empty_body
///     Unreadable                         400     invalid_alarms
///     Changed                            409     alarms_changed
///     PersistFailed                      503     persist_failed
[[nodiscard]] boot::HttpResponse alarmFaultResponse(
    const AlarmTableFault& fault);

}  // namespace api
