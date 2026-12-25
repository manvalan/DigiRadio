// uses-cert: stamp-file GOLD EA15-AF6C-A20A-2482
/// @file
/// One page of the history, copied out of the ring under its lock.
#pragma once

#include <array>
#include <cstddef>
#include <optional>

#include "api/electrical_codec_constants.hpp"
#include "power/electrical_history.hpp"

namespace api {

/// One sample with its whole minute.
// uses-cert: stamp GOLD 6E46-75EA-3505-F410
struct HistoryRow {
    /// Minutes since the boot.
    power::UptimeMinute minute{0};
    /// The sample.
    power::ElectricalSample sample{};
};

/// At most kHistoryPageSamples rows, oldest first.
// uses-cert: stamp GOLD 77BC-6D0E-BC72-6FF2
struct HistoryPage {
    /// The rows; the first count are used.
    std::array<HistoryRow, kHistoryPageSamples> rows{};
    /// Rows used.
    std::size_t count{0};
    /// Samples the history holds.
    std::size_t total{0};
    /// Where the next page starts; nothing on the last one.
    std::optional<power::UptimeMinute> next{};
};

/// The page that starts at the first sample of that minute or later.
[[nodiscard]] HistoryPage pageOf(
    const power::ElectricalHistory& history,
    power::UptimeMinute from) noexcept;

}  // namespace api
