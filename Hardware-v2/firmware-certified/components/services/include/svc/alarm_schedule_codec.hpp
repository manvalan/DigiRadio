// uses-cert: stamp-file GOLD CDE1-0C49-791C-A3E6
/// @file
/// Stored form of the alarms: version, count, fixed-length records and
/// CRC-32.
#pragma once

#include <cstdint>
#include <vector>

#include "svc/alarm_schedule.hpp"

namespace svc {

/// Turns the alarms into the bytes that are stored.
// uses-cert: stamp GOLD 0B15-8271-9D55-4F0C
class AlarmScheduleCodec {
public:
    /// The bytes of the alarms.
    static std::vector<std::uint8_t> encode(const AlarmSchedule& schedule);
};

}  // namespace svc
