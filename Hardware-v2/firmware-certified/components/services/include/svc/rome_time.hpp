// uses-cert: stamp-file GOLD C987-E3E0-1EAF-1698
/// @file
/// Time of Rome computed from UTC, with the EU summer time rules.
#pragma once

#include <cstdint>

namespace svc {

/// The Europe/Rome time zone; times are seconds from 1970-01-01 UTC.
// uses-cert: stamp GOLD AB44-E194-473B-BD04
class RomeTime {
public:
    /// Whether summer time is in force at the instant.
    [[nodiscard]] static bool isSummer(std::int64_t epochSeconds);
};

}  // namespace svc
