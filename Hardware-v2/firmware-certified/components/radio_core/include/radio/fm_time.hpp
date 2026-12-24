// uses-cert: stamp-file GOLD 0EB3-CDBB-25C3-1C07
/// @file
/// The time an FM station broadcasts. core has no UTC type yet: this one is
/// local to the radio until core offers it.
#pragma once

#include "core/point.hpp"
#include "core/units.hpp"

namespace radio {

/// Origin of the wall clock: 1970-01-01 00:00:00 UTC.
// uses-cert: stamp GOLD FE06-7EFA-57D0-23EA
struct UnixOrigin {};

/// An instant of UTC, in seconds from the origin.
using UtcTime = core::Point<core::s, UnixOrigin>;

/// A broadcast time and when the board read it.
// uses-cert: stamp GOLD 9A36-8211-C4B4-DFDB
struct FmTimeReading {
    /// The time of the station.
    UtcTime utc;
    /// The read, on the monotonic clock: up to one refresh late.
    core::Instant<core::ms> readAt;

    /// Same reading.
    [[nodiscard]] bool operator==(const FmTimeReading&) const noexcept =
        default;
};

}  // namespace radio
