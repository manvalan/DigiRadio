// uses-cert: stamp-file GOLD EA51-10F5-1AFC-0665
/// @file
/// Tests of the saved journal of the alarms.
#include <gtest/gtest.h>

#include <cstdint>
#include <expected>
#include <vector>

#include "alarm_journal_codec_test_constants.hpp"
#include "alarm_journal_test_constants.hpp"
#include "fake_key_value_store.hpp"
#include "svc/alarm_journal_codec.hpp"
#include "svc/alarm_journal_store.hpp"

namespace {

using namespace alarm_test;
using station_test::FakeKeyValueStore;
using svc::AlarmJournalStore;
using svc::AlarmStoreError;
using svc::JournalSeen;
using svc::StoreError;
using svc::StoreKey;

/// The entry of the first alarm at Monday 07:00.
// uses-cert: stamp GOLD 95C9-140D-F497-2F91
svc::JournalEntry mondayEntry()
{
    return {*svc::AlarmId::make(1),
            svc::LocalMinute{core::Delay<svc::minute>{kMondaySeven}},
            svc::AlarmOutcome::Triggered};
}

/// Whether the journal holds the Monday firing.
// uses-cert: stamp GOLD 4D4A-A496-C15C-5D72
JournalSeen seenMonday(const AlarmJournalStore& store)
{
    return store.journal().seen(mondayEntry().id, mondayEntry().minute);
}

/// What load refuses with.
// uses-cert: stamp GOLD BDB1-8DB4-A835-34B0
std::expected<void, AlarmStoreError> failed(AlarmStoreError error)
{
    return std::unexpected(error);
}

/// Fixture: a journal over the fake store.
// uses-cert: stamp GOLD A87B-3B33-5C04-B2E5
class AlarmJournalStoreTest : public ::testing::Test {
protected:
    FakeKeyValueStore kv_;
    AlarmJournalStore store_{kv_};
};

// uses-cert: stamp GOLD CA81-8A2E-7939-1C8B
TEST_F(AlarmJournalStoreTest, AMissingJournalIsEmptyAndNothingIsWritten)
{
    EXPECT_TRUE(store_.load());
    EXPECT_FALSE(store_.journal().latest());
    EXPECT_EQ(kv_.state().writes, 0U);
}

// uses-cert: stamp GOLD BB0A-9E06-4910-CC22
TEST_F(AlarmJournalStoreTest, ARestartStillSeesTheFiring)
{
    ASSERT_TRUE(store_.load());
    EXPECT_TRUE(store_.record(mondayEntry()));

    AlarmJournalStore restarted{kv_};
    EXPECT_TRUE(restarted.load());

    EXPECT_EQ(seenMonday(restarted), JournalSeen::Yes);
    EXPECT_EQ(kv_.state().values.size(), 1U);
    EXPECT_TRUE(kv_.state().values.contains(StoreKey::AlarmJournal));
}

// uses-cert: stamp GOLD 10DD-92DE-00BF-9A8A
TEST_F(AlarmJournalStoreTest, DamagedOrNewerBytesGiveAnEmptyJournal)
{
    for (const std::vector<std::uint8_t>& saved :
         {std::vector<std::uint8_t>{kJournalWrittenVersion},
          std::vector<std::uint8_t>(kEmptyJournalBytes,
                                    kJournalFutureVersion)}) {
        ASSERT_TRUE(store_.record(mondayEntry()));
        kv_.state().values[StoreKey::AlarmJournal] = saved;

        EXPECT_EQ(store_.load(), failed(AlarmStoreError::Unreadable));
        EXPECT_FALSE(store_.journal().latest());
        EXPECT_EQ(kv_.state().values[StoreKey::AlarmJournal], saved);
    }
}

// uses-cert: stamp GOLD 5377-A2E8-D5AB-79ED
TEST_F(AlarmJournalStoreTest, AFailedReadGivesAnEmptyJournal)
{
    ASSERT_TRUE(store_.record(mondayEntry()));
    kv_.state().readFailure = StoreError::ReadFailed;
    EXPECT_EQ(store_.load(), failed(AlarmStoreError::ReadFailed));
    EXPECT_FALSE(store_.journal().latest());

    kv_.state().readFailure = StoreError::TooLarge;
    EXPECT_EQ(store_.load(), failed(AlarmStoreError::Unreadable));
}

// uses-cert: stamp GOLD 66DA-71DE-8910-C7F9
TEST_F(AlarmJournalStoreTest, TheNextRecordWritesOverAnUnreadableJournal)
{
    kv_.state().values[StoreKey::AlarmJournal] = {kJournalFutureVersion};
    ASSERT_FALSE(store_.load());

    EXPECT_TRUE(store_.record(mondayEntry()));

    EXPECT_EQ(kv_.state().values[StoreKey::AlarmJournal],
              svc::AlarmJournalCodec::encode(store_.journal()));
    EXPECT_EQ(kv_.state().writes, 1U);
}

// uses-cert: stamp GOLD B825-4B51-7FAE-B1C9
TEST_F(AlarmJournalStoreTest, AFailedWriteKeepsTheEntryInRam)
{
    kv_.state().writeFailure = StoreError::WriteFailed;

    EXPECT_EQ(store_.record(mondayEntry()),
              failed(AlarmStoreError::PersistFailed));

    EXPECT_EQ(seenMonday(store_), JournalSeen::Yes);
}

}  // namespace
