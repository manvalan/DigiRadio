// uses-cert: stamp-file GOLD 3C11-9066-9E41-495E
/// @file
/// Byte layout of the stored journal of the alarms.
#pragma once

#include <cstddef>
#include <cstdint>

#include "svc/alarm_constants.hpp"

namespace svc {

/// Version written as the first byte of the stored journal.
inline constexpr std::uint8_t kAlarmJournalVersion = 1;

/// Header of the stored journal: version and number of records. The CRC-32
/// of all the bytes before it closes the blob.
inline constexpr std::size_t kJournalVersionOffset = 0;
inline constexpr std::size_t kJournalCountOffset = 1;
inline constexpr std::size_t kJournalHeaderBytes = 2;

/// Offsets inside one record: identity (a word), minute (two words, the
/// lower first) and outcome (a byte).
inline constexpr std::size_t kJournalMinuteOffset = kWordBytes;
inline constexpr std::size_t kJournalOutcomeOffset =
    kJournalMinuteOffset + 2 * kWordBytes;
inline constexpr std::size_t kJournalRecordBytes = kJournalOutcomeOffset + 1;

}  // namespace svc
