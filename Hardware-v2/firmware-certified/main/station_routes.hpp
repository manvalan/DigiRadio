// uses-cert: stamp-file GOLD EF10-EDFB-9DA0-0FC0
/// @file
/// The saved-station routes of the API, over the station list the services
/// keep.
#pragma once

#include "api/command_gate.hpp"
#include "api/listen_answers.hpp"
#include "api/station_endpoints.hpp"
#include "api/station_recaller.hpp"
#include "api/station_reset_endpoint.hpp"
#include "api/station_tune_endpoint.hpp"
#include "api/tuner_control.hpp"
#include "compose/monotonic_millis_clock.hpp"
#include "composition/no_stored_profile.hpp"
#include "core/monotonic_clock.hpp"
#include "svc/last_station_memory.hpp"
#include "svc/listener_choice.hpp"
#include "svc/station_store.hpp"

namespace firmware {

/// What the station routes reach: the list, read and written and reset when
/// unreadable, and what a recall tunes and remembers.
// uses-cert: stamp GOLD A3ED-D7EE-9AD7-5201
struct StationPorts {
    /// The list, safe to use from several tasks.
    svc::IStationStore& list;
    /// The reset of an unreadable list.
    svc::IStationReset& reset;
    /// The tuner; Unavailable until the radio exists.
    api::ITunerControl& tuner;
    /// Records the last station in the state the resume reads; it protects
    /// itself between tasks.
    svc::IListenerChoice& choice;
    /// Dates that record.
    const core::IMonotonicClock& clock;
};

/// POST /api/stations/tune and what a recall stands on.
// uses-cert: stamp GOLD DDD6-B514-3CB0-6A66
struct StationRecallSide {
    /// Builds the route over the ports, the command gate and the start of
    /// listening, which must outlive it.
    StationRecallSide(const StationPorts& ports,
                      const api::ICommandGate& gate,
                      const api::ListenPorts& listen) noexcept;

    /// The clock of the board as the services ask it.
    compose::MonotonicMillisClock clock;
    /// The last station, a choice of the listener.
    svc::LastStationMemory last;
    /// No sound profiles yet: a recall leaves the sound as it is.
    composition::NoStoredProfile profile;
    /// Tune, play and remember.
    api::StationRecaller recaller;
    /// POST a recall.
    api::StationTuneEndpoint tune;
};

/// GET and POST /api/stations, /remove, /reorder, /reset and /tune.
// uses-cert: stamp GOLD D291-0F1D-F07A-595C
struct StationRoutes {
    /// Builds the routes over the list, the command gate and the start of
    /// listening, which must outlive them.
    StationRoutes(const StationPorts& ports, const api::ICommandGate& gate,
                  const api::ListenPorts& listen) noexcept;

    /// GET the list and POST a station.
    api::StationsEndpoint list;
    /// POST a removal.
    api::StationRemoveEndpoint remove;
    /// POST a move.
    api::StationReorderEndpoint reorder;
    /// POST the reset of an unreadable list.
    api::StationsResetEndpoint reset;
    /// POST a recall, as `recall.tune`.
    StationRecallSide recall;
};

}  // namespace firmware
