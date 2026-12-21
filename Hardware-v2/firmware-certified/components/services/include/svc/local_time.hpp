// uses-cert: stamp-file GOLD D6AC-C561-DFD2-2171
/// @file
/// A moment of the week in local time.
#pragma once

#include <cstdint>

namespace svc {

/// Day of the week and time of day; weekday is 0 for Monday up to 6 for
/// Sunday.
// uses-cert: stamp GOLD CE42-A8BC-B81F-1DAE
struct LocalTime {
    std::uint8_t weekday;
    std::uint8_t hour;
    std::uint8_t minute;

    /// Same weekday, hour and minute.
    bool operator==(const LocalTime&) const = default;
};

}  // namespace svc
