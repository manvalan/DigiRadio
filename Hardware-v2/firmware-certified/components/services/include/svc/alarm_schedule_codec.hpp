// uses-cert: stamp-file GOLD 7718-1324-7230-1EEA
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
// uses-cert: stamp GOLD 3EDD-A5F8-C0BA-A852
class AlarmScheduleCodec {
public:
    /// The bytes of the alarms.
    static std::vector<std::uint8_t> encode(const AlarmSchedule& schedule);

    /// All the alarms held by the bytes, or why they are refused.
    static std::expected<AlarmSchedule, AlarmBlobError> decode(
        std::span<const std::uint8_t> bytes);
};

}  // namespace svc
