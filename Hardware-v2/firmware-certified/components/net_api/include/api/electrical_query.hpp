// uses-cert: stamp-file GOLD A4A7-9C51-71EF-F87A
/// @file
/// The query of GET /api/system/electrical: history=1 and from=<minute>.
#pragma once

#include <optional>
#include <string_view>

#include "power/electrical_sample.hpp"

namespace api {

/// Whether the series is asked for.
enum class HistoryAsk { Without, With };

/// What the query asks.
// uses-cert: stamp GOLD 8AFE-6A88-65A9-62DD
struct ElectricalQuery {
    /// The series.
    HistoryAsk history{HistoryAsk::Without};
    /// First minute of the page; 0 starts at the oldest.
    power::UptimeMinute from{0};
};

/// The query of this text, "history=1&from=120". Other names are ignored;
/// nothing when "history" is not 0 or 1 or "from" is not a minute.
[[nodiscard]] std::optional<ElectricalQuery> parseElectricalQuery(
    std::string_view text) noexcept;

}  // namespace api
