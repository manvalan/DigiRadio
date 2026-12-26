// uses-cert: stamp-file GOLD 7AAD-63F8-F0B6-87FB
/// @file
/// Why the alarm table of the app is refused.
#pragma once

#include <cstdint>

namespace svc {

/// Why a row of the alarm table cannot be taken or shown.
enum class AlarmTableError : std::uint8_t {
    /// The preset is not a position of the station list.
    BadPreset,
    /// The station of the row is no longer in the list.
    StationGone,
    /// A web radio row, refused until the full stream exists.
    WebNotAvailable,
    /// More rows than the table holds.
    TooMany,
    /// The station list is not loaded, so no preset can be resolved.
    ListNotLoaded,
};

}  // namespace svc
