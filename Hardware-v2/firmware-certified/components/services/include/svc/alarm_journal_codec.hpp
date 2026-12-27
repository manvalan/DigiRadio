// uses-cert: stamp-file GOLD BD5E-122D-5280-10E9
/// @file
/// Stored form of the journal of the alarms: version, count, fixed-length
/// records and CRC-32.
#pragma once

#include <cstdint>
#include <expected>
#include <span>
#include <vector>

#include "svc/alarm_journal.hpp"
#include "svc/alarm_schedule_codec.hpp"

namespace svc {

/// Turns the journal into the bytes that are stored.
// uses-cert: stamp GOLD D929-6FE2-9380-5E28
class AlarmJournalCodec {
public:
    /// The bytes of the journal.
    static std::vector<std::uint8_t> encode(const AlarmJournal& journal);

    /// The whole journal held by the bytes, or why they are refused.
    static std::expected<AlarmJournal, AlarmBlobError> decode(
        std::span<const std::uint8_t> bytes);
};

}  // namespace svc
