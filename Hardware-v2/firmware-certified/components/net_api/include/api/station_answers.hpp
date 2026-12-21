// uses-cert: stamp-file GOLD 06E6-777E-6CB4-70C8
/// @file
/// The answers the station endpoints share. To a change of the saved
/// stations that the store refused:
///
///     error          add  remove  reorder  reset  reason
///     Full           409  409     409      409    full
///     Duplicate      409  409     409      409    duplicate
///     SlotInUse      409  409     409      409    slot_in_use
///     NotFound       404  404     409      404    not_found
///     PersistFailed  409  409     409      409    persist_failed
///     NotConfirmed   400  400     400      400    not_confirmed
///     NotUnreadable  409  409     409      409    not_unreadable
///
/// To a failed recall:
///
///     failure           status  reason
///     TunerUnavailable  503     unavailable
///     AnalogOff         503     analog_off
///     NotBooted         503     not_booted
///     TuneFailed        500     tune_failed
///     StoreFailed       500     store_failed
///
/// The 503 reasons are those of the port failure table (see
/// api/endpoint_answers.hpp). The last two reasons are the legacy ones.
#pragma once

#include <cstdint>
#include <optional>

#include "api/station_recaller.hpp"
#include "boot/http_types.hpp"
#include "svc/station_list.hpp"
#include "svc/station_store_port.hpp"

namespace api {

/// Which column of the table answers.
enum class StationChange : std::uint8_t {
    /// Add, remove and reset.
    Edit,
    /// Reorder, which the legacy firmware answers apart.
    Move
};

/// The answer to a change the store refused.
[[nodiscard]] boot::HttpResponse stationRefusal(StationChange change,
                                                svc::StationListError error);

/// 503 with the reason why the saved list cannot be served, or nothing
/// when it is loaded.
[[nodiscard]] std::optional<boot::HttpResponse> stationListStop(
    svc::StationListCondition condition);

/// The answer to a failed recall.
[[nodiscard]] boot::HttpResponse recallFailureResponse(RecallFailure failure);

}  // namespace api
