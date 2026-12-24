// uses-cert: stamp-file GOLD 1E03-6D5B-562A-1A54
/// @file
/// Stored form of the alarms: version, count, fixed-length records and
/// CRC-32.
#pragma once

#include <cstdint>
#include <expected>
#include <span>
#include <vector>

#include "svc/alarm_schedule.hpp"

namespace svc {

/// Why stored bytes are not a table of alarms.
enum class AlarmBlobError : std::uint8_t { UnknownVersion, Corrupt };

/// Turns the alarms into the bytes that are stored.
// uses-cert: stamp GOLD 5472-05F0-4171-B31A
class AlarmScheduleCodec {
public:
    /// The bytes of the alarms.
    static std::vector<std::uint8_t> encode(const AlarmSchedule& schedule);

    /// All the alarms held by the bytes, or why they are refused.
    static std::expected<AlarmSchedule, AlarmBlobError> decode(
        std::span<const std::uint8_t> bytes);
};

}  // namespace svc
