// uses-cert: stamp-file GOLD 2DD3-91EA-49EB-E93A
/// @file
/// Port of the time read from the DAB multiplex.
#pragma once

#include <optional>

#include "core/point.hpp"
#include "core/units.hpp"

namespace radio {

/// The UTC time a multiplex gave and when it was read.
// uses-cert: stamp GOLD 91CB-F178-9C96-4D7F
struct DabTimeReading {
    /// Seconds from 1970-01-01 00:00:00 UTC.
    core::Delay<core::s> sinceUnixEpoch;
    /// The instant of the monotonic clock at which it was true.
    core::Instant<core::ms> readAt;
};

/// Keeps the last time read from the DAB multiplex.
// uses-cert: stamp GOLD 1E0C-95DD-EA08-EBD7
class IDabTimeSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IDabTimeSource() = default;

    /// The last reading, or nothing before the first one. A copy, safe from
    /// any task: it never accesses the bus.
    [[nodiscard]] virtual std::optional<DabTimeReading> latestTime() const = 0;
};

}  // namespace radio
