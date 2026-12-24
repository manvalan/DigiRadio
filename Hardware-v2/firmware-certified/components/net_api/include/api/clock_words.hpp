// uses-cert: stamp-file GOLD CB71-9F5D-CAFC-AA58
/// @file
/// Words of GET /api/clock.
#pragma once

#include <array>
#include <string_view>

namespace api {

/// svc::ClockState, in the order of the enum.
inline constexpr auto kClockStateNames =
    std::to_array<std::string_view>({"not_synced", "synced", "holdover"});

/// svc::TimeSource, in the order of the enum.
inline constexpr auto kClockSourceNames = std::to_array<std::string_view>(
    {"network", "dab", "app", "retained"});

}  // namespace api
