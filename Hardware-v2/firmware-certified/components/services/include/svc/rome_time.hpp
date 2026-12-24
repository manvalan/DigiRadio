// uses-cert: stamp-file GOLD D190-109E-2E02-49C4
/// @file
/// Time of Rome computed from UTC, with the EU summer time rules.
#pragma once

#include "svc/local_time.hpp"
#include "svc/utc_time.hpp"

namespace svc {

/// The Europe/Rome time zone.
// uses-cert: stamp GOLD 8A2D-F509-77AB-799F
class RomeTime {
public:
    /// Weekday, hour and minute in Rome at the instant.
    [[nodiscard]] static LocalTime fromUtc(UtcTime utc);

    /// Whether summer time is in force at the instant.
    [[nodiscard]] static bool isSummer(UtcTime utc);
};

}  // namespace svc
