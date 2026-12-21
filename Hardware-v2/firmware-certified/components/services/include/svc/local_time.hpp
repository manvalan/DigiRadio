// uses-cert: stamp-file GOLD 00DC-CD17-66CF-C954
/// @file
/// A moment of the week, already in local time.
#pragma once

#include <cstdint>

namespace svc {

/// Day of the week, hour and minute of the local clock.
// uses-cert: stamp GOLD 906D-C3C5-8ECC-68F9
struct LocalTime {
    /// 0 is Monday, 6 is Sunday.
    std::uint8_t weekday;
    /// 0 to 23.
    std::uint8_t hour;
    /// 0 to 59.
    std::uint8_t minute;

    /// Equal when all three are equal.
    [[nodiscard]] bool operator==(const LocalTime&) const = default;
};

}  // namespace svc
