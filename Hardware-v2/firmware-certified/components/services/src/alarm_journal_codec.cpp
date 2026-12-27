// uses-cert: stamp-file GOLD 561E-5471-8FD8-33DF
/// @file
/// Byte layout of the stored journal.

#include "svc/alarm_journal_codec.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <vector>

#include "core/crc32.hpp"
#include "core/little_endian.hpp"
#include "svc/alarm_journal_constants.hpp"

namespace svc {

namespace {

/// Appends the minute as two words, the lower first.
// uses-cert: stamp GOLD 3B7D-1602-BE7C-736C
void appendMinute(std::vector<std::uint8_t>& out, LocalMinute minute)
{
    const auto count =
        static_cast<std::uint64_t>(minute.fromOrigin().value());
    core::appendU32Le(out, static_cast<std::uint32_t>(count));
    core::appendU32Le(
        out, static_cast<std::uint32_t>(count >> (kWordBytes * kByteBits)));
}

/// The minute stored in a record.
// uses-cert: stamp GOLD F7C4-0C26-30FF-3361
LocalMinute minuteAt(std::span<const std::uint8_t> record)
{
    const std::uint64_t low = core::readU32Le(record, kJournalMinuteOffset);
    const std::uint64_t high =
        core::readU32Le(record, kJournalMinuteOffset + kWordBytes);
    const std::uint64_t count = low | (high << (kWordBytes * kByteBits));
    return LocalMinute{
        core::Delay<svc::minute>{static_cast<std::int64_t>(count)}};
}

/// Checks the version first, then the length and the CRC-32.
// uses-cert: stamp GOLD B739-A58C-E4F6-96DA
std::expected<void, AlarmBlobError> checkFrame(
    std::span<const std::uint8_t> bytes)
{
    if (bytes.size() < kJournalHeaderBytes + kWordBytes) {
        return std::unexpected(AlarmBlobError::Corrupt);
    }
    if (bytes[kJournalVersionOffset] != kAlarmJournalVersion) {
        return std::unexpected(AlarmBlobError::UnknownVersion);
    }
    const std::size_t count = bytes[kJournalCountOffset];
    const std::size_t body = bytes.size() - kWordBytes;
    if (count > kMaxAlarms ||
        body != kJournalHeaderBytes + count * kJournalRecordBytes ||
        core::crc32(bytes.first(body)) != core::readU32Le(bytes, body)) {
        return std::unexpected(AlarmBlobError::Corrupt);
    }
    return {};
}

/// The entry of a record, or nothing for an identity or an outcome that
/// encode never writes.
// uses-cert: stamp GOLD 0C76-3BC9-D592-BE6F
std::optional<JournalEntry> entryOf(std::span<const std::uint8_t> record)
{
    const auto id = AlarmId::make(core::readU32Le(record, 0));
    const std::uint8_t outcome = record[kJournalOutcomeOffset];
    if (!id ||
        outcome > static_cast<std::uint8_t>(AlarmOutcome::WakeRefused)) {
        return std::nullopt;
    }
    return JournalEntry{*id, minuteAt(record),
                        static_cast<AlarmOutcome>(outcome)};
}

/// Whether the journal holds an entry of that alarm.
// uses-cert: stamp GOLD 7BCD-6194-A611-4793
bool holds(const AlarmJournal& journal, AlarmId id)
{
    return std::ranges::any_of(journal.entries(), [id](const auto& entry) {
        return entry && entry->id == id;
    });
}

/// All the records of a checked frame, or Corrupt: never part of them.
// uses-cert: stamp GOLD DABA-33AF-013B-157E
std::expected<AlarmJournal, AlarmBlobError> readRecords(
    std::span<const std::uint8_t> bytes)
{
    AlarmJournal journal;
    const std::size_t count = bytes[kJournalCountOffset];
    for (std::size_t index = 0; index < count; ++index) {
        const auto entry = entryOf(bytes.subspan(
            kJournalHeaderBytes + index * kJournalRecordBytes,
            kJournalRecordBytes));
        if (!entry || holds(journal, entry->id)) {
            return std::unexpected(AlarmBlobError::Corrupt);
        }
        journal.record(*entry);
    }
    return journal;
}

}  // namespace

// uses-cert: stamp GOLD AF43-CF34-4D92-5345
std::vector<std::uint8_t> AlarmJournalCodec::encode(
    const AlarmJournal& journal)
{
    std::vector<std::uint8_t> bytes{kAlarmJournalVersion, 0};
    for (const auto& entry : journal.entries()) {
        if (entry) {
            ++bytes[kJournalCountOffset];
            core::appendU32Le(bytes, entry->id.value());
            appendMinute(bytes, entry->minute);
            bytes.push_back(static_cast<std::uint8_t>(entry->outcome));
        }
    }
    core::appendU32Le(bytes, core::crc32(bytes));
    return bytes;
}

// uses-cert: stamp GOLD FD99-0FE0-85CB-0E27
std::expected<AlarmJournal, AlarmBlobError> AlarmJournalCodec::decode(
    std::span<const std::uint8_t> bytes)
{
    return checkFrame(bytes).and_then(
        [bytes] { return readRecords(bytes); });
}

}  // namespace svc
