// uses-cert: stamp-file GOLD 4A70-3D70-E8D6-1A22
/// @file
/// Tests of the stored form of the journal of the alarms.
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#include "alarm_journal_codec_test_constants.hpp"
#include "alarm_journal_test_constants.hpp"
#include "core/crc32.hpp"
#include "core/little_endian.hpp"
#include "svc/alarm_journal_codec.hpp"

namespace {

using namespace alarm_test;
using svc::AlarmBlobError;
using svc::AlarmJournal;
using svc::AlarmJournalCodec;
using svc::AlarmOutcome;
using Bytes = std::vector<std::uint8_t>;

/// The entry of the alarm with this number, fired at that minute.
// uses-cert: stamp GOLD C81C-61B8-74AC-9765
svc::JournalEntry entryOf(std::uint32_t number, std::int64_t at,
                          AlarmOutcome outcome)
{
    return {*svc::AlarmId::make(number),
            svc::LocalMinute{core::Delay<svc::minute>{at}}, outcome};
}

/// A journal with the alarms 1 to that number.
// uses-cert: stamp GOLD E69E-769C-6649-FE34
AlarmJournal journalOf(std::uint32_t count)
{
    AlarmJournal journal;
    for (std::uint32_t number = 1; number <= count; ++number) {
        journal.record(entryOf(number, kMondaySeven + number,
                               AlarmOutcome::Completed));
    }
    return journal;
}

/// The bytes with their CRC-32 written again.
// uses-cert: stamp GOLD 2562-1523-3B57-5880
Bytes resealed(Bytes bytes)
{
    bytes.resize(bytes.size() - kJournalChecksumSize);
    core::appendU32Le(bytes, core::crc32(bytes));
    return bytes;
}

/// The bytes of two entries with one byte changed and the CRC-32 right.
// uses-cert: stamp GOLD 1470-CEA4-0CE2-2B0B
Bytes changed(std::size_t offset, std::uint8_t value)
{
    Bytes bytes = AlarmJournalCodec::encode(journalOf(2));
    bytes[offset] = value;
    return resealed(bytes);
}

/// Why the bytes are refused, or nothing when they are read.
// uses-cert: stamp GOLD 0280-EF22-51AA-F562
std::optional<AlarmBlobError> refusal(const Bytes& bytes)
{
    const auto journal = AlarmJournalCodec::decode(bytes);
    return journal ? std::nullopt : std::optional(journal.error());
}

// uses-cert: stamp GOLD E386-7CD7-C15A-5787
TEST(AlarmJournalCodec, WritesVersionCountRecordsAndChecksum)
{
    const Bytes empty = AlarmJournalCodec::encode(AlarmJournal{});
    ASSERT_EQ(empty.size(), kEmptyJournalBytes);
    EXPECT_EQ(empty[kJournalVersionAt], kJournalWrittenVersion);
    EXPECT_EQ(empty[kJournalCountAt], 0);

    const Bytes full = AlarmJournalCodec::encode(journalOf(kNinthAlarm - 1));
    ASSERT_EQ(full.size(), kFullJournalBytes);
    const std::size_t body = full.size() - kJournalChecksumSize;
    EXPECT_EQ(core::readU32Le(full, body),
              core::crc32(std::span(full).first(body)));
}

// uses-cert: stamp GOLD 9E2E-0DE2-B6F8-D0F9
TEST(AlarmJournalCodec, ReadsBackEveryValue)
{
    AlarmJournal journal;
    journal.record(entryOf(1, kWideMinute, AlarmOutcome::SkippedBusy));
    journal.record(entryOf(2, kNegativeMinute, AlarmOutcome::Triggered));

    const Bytes bytes = AlarmJournalCodec::encode(journal);
    const auto read = AlarmJournalCodec::decode(bytes);

    ASSERT_TRUE(read);
    EXPECT_EQ(bytes[kJournalFirstOutcomeAt], kSkippedBusyNumber);
    const auto& first = *read->entries().front();
    EXPECT_EQ(first.outcome, AlarmOutcome::SkippedBusy);
    EXPECT_EQ(first.minute.fromOrigin().value(), kWideMinute);
    EXPECT_EQ(AlarmJournalCodec::encode(*read), bytes);
}

// uses-cert: stamp GOLD 38C7-8198-1504-7BC4
TEST(AlarmJournalCodec, ReadsBackTheOutcomesOfAnAlarmNotRung)
{
    const std::pair<AlarmOutcome, std::uint8_t> outcomes[] = {
        {AlarmOutcome::MissedOff, kMissedOffNumber},
        {AlarmOutcome::VolumeUnknown, kVolumeUnknownNumber},
        {AlarmOutcome::WakeRefused, kWakeRefusedNumber}};
    for (const auto& [outcome, number] : outcomes) {
        AlarmJournal journal;
        journal.record(entryOf(1, kMondaySeven, outcome));

        const Bytes bytes = AlarmJournalCodec::encode(journal);
        const auto read = AlarmJournalCodec::decode(bytes);

        ASSERT_TRUE(read);
        EXPECT_EQ(bytes[kJournalFirstOutcomeAt], number);
        EXPECT_EQ(read->entries().front()->outcome, outcome);
    }
}

// uses-cert: stamp GOLD 9C78-353D-9BA5-8D20
TEST(AlarmJournalCodec, RefusesAnotherVersion)
{
    EXPECT_EQ(refusal(changed(kJournalVersionAt, kJournalFutureVersion)),
              AlarmBlobError::UnknownVersion);
}

// uses-cert: stamp GOLD 0B7D-4BC6-DB27-7985
TEST(AlarmJournalCodec, RefusesAnUnknownOutcomeOrIdentity)
{
    EXPECT_EQ(
        refusal(changed(kJournalFirstOutcomeAt, kUnknownOutcomeNumber)),
        AlarmBlobError::Corrupt);
    EXPECT_EQ(refusal(changed(kJournalFirstIdentityAt, 0)),
              AlarmBlobError::Corrupt);
}

// uses-cert: stamp GOLD B2E6-C0ED-351E-E94C
TEST(AlarmJournalCodec, RefusesAnAlarmHeldTwice)
{
    EXPECT_EQ(refusal(changed(kJournalSecondIdentityAt, 1)),
              AlarmBlobError::Corrupt);
}

// uses-cert: stamp GOLD 7C7E-8741-24C5-C238
TEST(AlarmJournalCodec, RefusesBytesThatAreNotAWholeBlob)
{
    Bytes bytes = AlarmJournalCodec::encode(journalOf(2));
    bytes.back() ^= 1;
    EXPECT_EQ(refusal(bytes), AlarmBlobError::Corrupt);
    bytes.pop_back();
    EXPECT_EQ(refusal(bytes), AlarmBlobError::Corrupt);
    EXPECT_EQ(refusal({}), AlarmBlobError::Corrupt);
    EXPECT_EQ(refusal({kJournalWrittenVersion}), AlarmBlobError::Corrupt);
}

// uses-cert: stamp GOLD 6406-2481-A3F7-E9CA
TEST(AlarmJournalCodec, RefusesNineEntries)
{
    Bytes bytes = AlarmJournalCodec::encode(journalOf(kNinthAlarm - 1));
    Bytes ninth(bytes.begin() + kJournalFirstRecordAt,
                bytes.begin() + kJournalFirstRecordAt + kJournalRecordSize);
    ninth.front() = kNinthAlarm;
    bytes.insert(bytes.begin() + kJournalFirstRecordAt, ninth.begin(),
                 ninth.end());
    bytes[kJournalCountAt] = kNinthAlarm;
    EXPECT_EQ(refusal(resealed(bytes)), AlarmBlobError::Corrupt);
}

}  // namespace
