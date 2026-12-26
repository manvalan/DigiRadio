// uses-cert: stamp-file GOLD E63B-3116-2F9B-F9FD
/// @file
/// Values used by the tests of the stored journal of the alarms.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace alarm_test {

/// Header, 8 records of 13 bytes and the CRC-32; and the same for none.
inline constexpr std::size_t kFullJournalBytes = 110;
inline constexpr std::size_t kEmptyJournalBytes = 6;
inline constexpr std::size_t kJournalRecordSize = 13;
inline constexpr std::size_t kJournalFirstRecordAt = 2;
inline constexpr std::size_t kJournalChecksumSize = 4;

/// Offsets in the blob: version, count, identity and outcome of the first
/// record, identity of the second.
inline constexpr std::size_t kJournalVersionAt = 0;
inline constexpr std::size_t kJournalCountAt = 1;
inline constexpr std::size_t kJournalFirstIdentityAt = 2;
inline constexpr std::size_t kJournalFirstOutcomeAt = 14;
inline constexpr std::size_t kJournalSecondIdentityAt = 15;

inline constexpr std::uint8_t kJournalWrittenVersion = 1;
inline constexpr std::uint8_t kJournalFutureVersion = 2;

/// Numbers written for the outcomes, and the first one never written.
inline constexpr std::uint8_t kSkippedBusyNumber = 14;
inline constexpr std::uint8_t kMissedOffNumber = 15;
inline constexpr std::uint8_t kVolumeUnknownNumber = 16;
inline constexpr std::uint8_t kWakeRefusedNumber = 17;
inline constexpr std::uint8_t kUnknownOutcomeNumber = 18;

/// A minute that needs more than 32 bits, and one before 1970.
inline constexpr std::int64_t kWideMinute = 0x123456789A;
inline constexpr std::int64_t kNegativeMinute = -2;

}  // namespace alarm_test
