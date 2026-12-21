// uses-cert: stamp-file GOLD AFAC-F661-5366-0CBA
/// @file
/// Time of Rome computed from UTC, with the EU summer time rules.
#pragma once

#include <cstdint>

#include "svc/local_time.hpp"

namespace svc {

/// The Europe/Rome time zone; times are seconds from 1970-01-01 UTC.
// uses-cert: stamp GOLD 895C-08E4-7858-2C8A
class RomeTime {
public:
    /// Weekday, hour and minute in Rome at the instant.
    [[nodiscard]] static LocalTime fromUtc(std::int64_t epochSeconds);

    /// Whether summer time is in force at the instant.
    [[nodiscard]] static bool isSummer(std::int64_t epochSeconds);
};

}  // namespace svc
