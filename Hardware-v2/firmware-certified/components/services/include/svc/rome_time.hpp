// uses-cert: stamp-file GOLD 072A-6B90-CB47-788A
/// @file
/// Time of Rome computed from UTC, with the EU summer time rules.
#pragma once

#include "svc/local_time.hpp"
#include "svc/utc_time.hpp"

namespace svc {

/// The Europe/Rome time zone.
// uses-cert: stamp GOLD B359-6F6A-4B6F-DBE6
class RomeTime {
public:
    /// Weekday, hour and minute in Rome at the instant.
    [[nodiscard]] static LocalTime fromUtc(UtcTime utc);

    /// Whether summer time is in force at the instant.
    [[nodiscard]] static bool isSummer(UtcTime utc);
};

}  // namespace svc
