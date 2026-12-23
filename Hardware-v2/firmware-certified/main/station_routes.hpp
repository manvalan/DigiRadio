// uses-cert: stamp-file GOLD BE9B-D842-3A17-AE1F
/// @file
/// The saved-station routes of the API, over the station list the services
/// keep.
#pragma once

#include "api/command_gate.hpp"
#include "api/station_endpoints.hpp"
#include "api/station_reset_endpoint.hpp"
#include "svc/station_store.hpp"

namespace firmware {

/// The station list as the routes reach it: read and written, and reset
/// when unreadable.
// uses-cert: stamp GOLD D52B-724E-EE87-38D7
struct StationPorts {
    /// The list, safe to use from several tasks.
    svc::IStationStore& list;
    /// The reset of an unreadable list.
    svc::IStationReset& reset;
};

/// GET and POST /api/stations, /remove, /reorder and /reset. The recall is
/// not here: the app tunes a saved station with the tuner routes.
// uses-cert: stamp GOLD 3C4F-09E0-A911-7528
struct StationRoutes {
    /// Builds the routes over the list and the command gate, which must
    /// outlive them.
    StationRoutes(const StationPorts& ports,
                  const api::ICommandGate& gate) noexcept;

    /// GET the list and POST a station.
    api::StationsEndpoint list;
    /// POST a removal.
    api::StationRemoveEndpoint remove;
    /// POST a move.
    api::StationReorderEndpoint reorder;
    /// POST the reset of an unreadable list.
    api::StationsResetEndpoint reset;
};

}  // namespace firmware
