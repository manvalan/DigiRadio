// uses-cert: stamp-file GOLD 1F6E-70F8-9A8D-B97B
/// @file
/// Composition of the electrical route: the history, its sampler and the
/// reading.
#pragma once

#include "api/electrical_endpoint.hpp"
#include "power/board_loads.hpp"
#include "power/history_sampler.hpp"
#include "power/status_fanout.hpp"

namespace firmware {

/// GET /api/system/electrical over the status the power monitor publishes
/// and the one history of the board.
// uses-cert: stamp GOLD 3605-DF8F-4112-2196
struct ElectricalRoute {
    /// Builds the history, the sampler and the route; everything outlives
    /// them.
    ElectricalRoute(const power::LoadViews& views,
                    power::PowerStatusCell& status,
                    const api::ICommandGate& gate) noexcept;

    /// The one history of the board: 12 h, empty at every boot. Its ring is
    /// part of this object, so of the board.
    power::HistoryCell history;
    /// The loads, for the sampler and the route.
    power::BoardLoads loads;
    /// One sample a minute.
    power::HistorySampler sampler;
    /// Where the power monitor publishes: the status cell, then the
    /// sampler.
    power::StatusFanout observer;
    /// GET /api/system/electrical.
    api::ElectricalEndpoint endpoint;
};

}  // namespace firmware
