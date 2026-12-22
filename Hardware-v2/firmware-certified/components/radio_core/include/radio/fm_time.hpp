// uses-cert: stamp-file GOLD DB29-B3C3-63B5-A989
/// @file
/// The time an FM station broadcasts. core has no UTC type yet: this one is
/// local to the radio until core offers it.
#pragma once

#include "core/point.hpp"
#include "core/units.hpp"

namespace radio {

/// Origin of the wall clock: 1970-01-01 00:00:00 UTC.
// uses-cert: stamp GOLD 5254-0BB4-DC1B-F331
struct UnixOrigin {};

/// An instant of UTC, in seconds from the origin.
using UtcTime = core::Point<core::s, UnixOrigin>;

/// A broadcast time and when the board read it.
// uses-cert: stamp GOLD 1A78-1890-BFF7-49EC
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
