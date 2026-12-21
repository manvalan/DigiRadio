// uses-cert: stamp-file GOLD A627-D2EF-18BF-D773
/// @file
/// The answers to a change of the saved stations that the store refused:
///
///     error          add  remove  reorder  reset  reason
///     Full           409  409     409      409    full
///     Duplicate      409  409     409      409    duplicate
///     SlotInUse      409  409     409      409    slot_in_use
///     NotFound       404  404     409      404    not_found
///     PersistFailed  409  409     409      409    persist_failed
///     NotConfirmed   400  400     400      400    not_confirmed
///     NotUnreadable  409  409     409      409    not_unreadable
#pragma once

#include <cstdint>

#include "boot/http_types.hpp"
#include "svc/station_list.hpp"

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

}  // namespace api
