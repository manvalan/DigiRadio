// uses-cert: stamp-file GOLD 28FC-6B4A-F3FA-095F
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
/// To a recall the tuner could not do, always 500, with the legacy reasons:
/// store_failed for StoreFailed and tune_failed for every other failure.
#pragma once

#include <cstdint>
#include <optional>

#include "api/port_failure.hpp"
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

/// The answer to a recall the tuner could not do.
[[nodiscard]] boot::HttpResponse recallFailureResponse(PortFailure failure);

}  // namespace api
