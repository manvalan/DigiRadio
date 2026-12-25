// uses-cert: stamp-file GOLD D8A1-9973-07C4-9EAB
/// @file
/// JSON of GET /api/system/electrical. A figure that cannot be told is left
/// out, never written as zero; every figure says its kind.
#pragma once

#include <optional>
#include <string>

#include "api/electrical_history_page.hpp"
#include "api/json_builder.hpp"
#include "power/drain_estimate.hpp"
#include "power/loads_view.hpp"
#include "power/power_status_cell.hpp"

namespace api {

/// What the route answers.
// uses-cert: stamp GOLD F1CC-C00F-E9D0-2E07
struct ElectricalAnswer {
    /// The last round; nothing before the first.
    std::optional<power::PowerReport> report{};
    /// The loads now.
    power::Loads loads;
    /// The estimates.
    power::DrainFigures drain{};
    /// The page of the series, when asked.
    std::optional<HistoryPage> history{};
};

/// {"history_since_boot","capacity","input","system","battery","drain",
/// "loads","notes","history"}; a group with nothing to say is left out.
[[nodiscard]] std::string serializeElectrical(const ElectricalAnswer& answer);

/// Adds "drain", when there is an estimate.
void addDrain(JsonBuilder& body, const power::DrainFigures& drain);

/// Adds "history": the columns and the rows of the page, null where a value
/// was not read.
void addHistory(JsonBuilder& body, const HistoryPage& page);

}  // namespace api
