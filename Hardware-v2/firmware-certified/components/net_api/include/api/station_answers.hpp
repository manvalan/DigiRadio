// uses-cert: stamp-file GOLD DE88-05F0-884E-A910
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
///     step           cause               status  reason
///     Tune, Play     Unavailable         503     unavailable
///     Tune, Play     AnalogOff           503     analog_off
///     Tune, Play     NotBooted           409     not_booted
///     Tune, Play     StoreFailed         500     store_failed
///     Tune, Play     any other           500     tune_failed
///     Reapply        any PortFailure     500     audio_failed
///     Remember       any PlaybackError   500     store_failed
///
/// The not ready answers are those of the port failure table (see
/// api/endpoint_answers.hpp). The 500 reasons are the legacy ones.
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
