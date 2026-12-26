// uses-cert: stamp-file GOLD FAEF-2810-F1DD-FC34
/// @file
/// Tests of the saved table of alarms.
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <expected>
#include <vector>

#include "alarm_store_values.hpp"
#include "fake_key_value_store.hpp"
#include "svc/alarm_schedule_codec.hpp"
#include "svc/alarm_store.hpp"

namespace {

using namespace alarm_test;
using station_test::FakeKeyValueStore;
using svc::AlarmStore;
using svc::AlarmStoreCondition;
using svc::AlarmStoreError;
using svc::StoreError;
using svc::StoreKey;
using Bytes = std::vector<std::uint8_t>;

/// Saved bytes of a version of the future.
const Bytes kNewerBytes{kFutureVersion, 0, 0, 0, 0, 0};

/// The first identity.
const svc::AlarmId kFirst = *svc::AlarmId::make(1);

/// The confirmation of a reset.
// uses-cert: stamp GOLD C4F8-0543-A051-1546
svc::AlarmsResetConfirmation confirmed()
{
    return *svc::AlarmsResetConfirmation::create("reset-alarms");
}

/// The bytes of the table held by the store.
// uses-cert: stamp GOLD 87B2-4841-A948-C29F
Bytes held(const AlarmStore& store)
{
    return svc::AlarmScheduleCodec::encode(store.snapshot());
}

/// Fixture: alarms over the fake store.
// uses-cert: stamp GOLD DDB7-277B-0A72-5B39
class AlarmStoreTest : public ::testing::Test {
protected:
    /// Puts those bytes under the key of the alarms and loads them.
    // uses-cert: stamp GOLD 2BAE-9B6F-780A-308C
    std::expected<void, AlarmStoreError> loadOf(const Bytes& bytes)
    {
        kv_.state().values[StoreKey::Alarms] = bytes;
        return store_.load();
    }

    FakeKeyValueStore kv_;
    AlarmStore store_{kv_};
};

// uses-cert: stamp GOLD 2643-91BA-F03C-ACA9
TEST_F(AlarmStoreTest, AMissingTableIsLoadedEmptyWithoutAWrite)
{
    EXPECT_EQ(store_.condition(), AlarmStoreCondition::NotLoaded);
    EXPECT_TRUE(store_.load());
    EXPECT_EQ(store_.condition(), AlarmStoreCondition::Loaded);
    EXPECT_TRUE(store_.snapshot().entries().empty());
    EXPECT_EQ(kv_.state().writes, 0U);
}

// uses-cert: stamp GOLD 01C9-1614-77AD-E68F
TEST_F(AlarmStoreTest, TheChangesAreFoundAfterARestart)
{
    ASSERT_TRUE(store_.load());
    EXPECT_TRUE(store_.add(offAt(kHour)));
    EXPECT_TRUE(store_.add(offAt(kLastHour)));
    EXPECT_TRUE(store_.replace(kFirst, offAt(1)));
    EXPECT_TRUE(store_.remove(*svc::AlarmId::make(2)));

    AlarmStore restarted{kv_};
    EXPECT_TRUE(restarted.load());

    EXPECT_EQ(held(restarted), held(store_));
    ASSERT_EQ(restarted.snapshot().entries().size(), 1U);
    EXPECT_EQ(restarted.snapshot().entries().front().alarm, offAt(1));
    EXPECT_EQ(restarted.snapshot().nextId().value(), kThirdId);
    EXPECT_EQ(kv_.state().values.size(), 1U);
}

// uses-cert: stamp GOLD 842A-9495-1B1A-7EDD
TEST_F(AlarmStoreTest, AFullTableOrAnUnknownIdentityWritesNothing)
{
    ASSERT_TRUE(store_.load());
    for (std::size_t count = 0; count < kCapacity; ++count) {
        ASSERT_TRUE(store_.add(offAt(kHour)));
    }
    const auto unknown = *svc::AlarmId::make(kUnknownId);

    EXPECT_EQ(store_.add(offAt(kHour)), refused(AlarmStoreError::Full));
    EXPECT_EQ(store_.remove(unknown), refused(AlarmStoreError::NotFound));
    EXPECT_EQ(store_.replace(unknown, offAt(1)),
              refused(AlarmStoreError::NotFound));
    EXPECT_EQ(kv_.state().writes, kCapacity);
}

// uses-cert: stamp GOLD FD78-8E64-65CD-839A
TEST_F(AlarmStoreTest, BeforeALoadEveryChangeIsRefused)
{
    EXPECT_EQ(store_.add(offAt(kHour)), refused(AlarmStoreError::NotLoaded));
    EXPECT_EQ(store_.remove(kFirst), refused(AlarmStoreError::NotLoaded));
    EXPECT_EQ(store_.replace(kFirst, offAt(1)),
              refused(AlarmStoreError::NotLoaded));
    EXPECT_EQ(kv_.state().writes, 0U);
}

// uses-cert: stamp GOLD E58B-0E66-79D3-EBBB
TEST_F(AlarmStoreTest, AFailedReadIsTriedAgain)
{
    kv_.state().readFailure = StoreError::ReadFailed;
    EXPECT_EQ(store_.load(), refused(AlarmStoreError::ReadFailed));
    EXPECT_EQ(store_.condition(), AlarmStoreCondition::NotLoaded);
    EXPECT_EQ(store_.add(offAt(kHour)), refused(AlarmStoreError::NotLoaded));
    EXPECT_EQ(kv_.state().writes, 0U);

    kv_.state().readFailure.reset();
    EXPECT_TRUE(store_.load());
    EXPECT_EQ(store_.condition(), AlarmStoreCondition::Loaded);
}

// uses-cert: stamp GOLD 259D-8935-0F47-8F30
TEST_F(AlarmStoreTest, UnreadableBytesAreNeverWrittenOver)
{
    EXPECT_EQ(loadOf(kNewerBytes), refused(AlarmStoreError::Unreadable));
    EXPECT_EQ(store_.condition(), AlarmStoreCondition::Unreadable);

    EXPECT_EQ(store_.add(offAt(kHour)), refused(AlarmStoreError::Unreadable));
    EXPECT_EQ(store_.remove(kFirst), refused(AlarmStoreError::Unreadable));
    EXPECT_EQ(store_.replace(kFirst, offAt(1)),
              refused(AlarmStoreError::Unreadable));

    EXPECT_EQ(kv_.state().writes, 0U);
    EXPECT_EQ(kv_.state().values[StoreKey::Alarms], kNewerBytes);
}

// uses-cert: stamp GOLD C99A-0A08-3C76-FB2D
TEST_F(AlarmStoreTest, ATableTooLongForTheStoreIsUnreadable)
{
    kv_.state().readFailure = StoreError::TooLarge;
    EXPECT_EQ(store_.load(), refused(AlarmStoreError::Unreadable));
    EXPECT_EQ(store_.condition(), AlarmStoreCondition::Unreadable);
}

// uses-cert: stamp GOLD 78A7-0A83-89D3-4D5B
TEST_F(AlarmStoreTest, AFailedWriteKeepsTheOldList)
{
    ASSERT_TRUE(store_.load());
    ASSERT_TRUE(store_.add(offAt(kHour)));
    const Bytes before = held(store_);
    kv_.state().writeFailure = StoreError::WriteFailed;

    EXPECT_EQ(store_.add(offAt(1)), refused(AlarmStoreError::PersistFailed));
    EXPECT_EQ(store_.remove(kFirst),
              refused(AlarmStoreError::PersistFailed));
    EXPECT_EQ(held(store_), before);
}

// uses-cert: stamp GOLD 8ABA-D109-3F9D-3637
TEST_F(AlarmStoreTest, OnlyTheExactTextConfirmsAReset)
{
    const auto wrong = svc::AlarmsResetConfirmation::create("reset-alarm");
    ASSERT_FALSE(wrong);
    EXPECT_EQ(wrong.error(), AlarmStoreError::NotConfirmed);
}

// uses-cert: stamp GOLD 4506-5DF8-59D4-89EA
TEST_F(AlarmStoreTest, OnlyUnreadableAlarmsCanBeReset)
{
    EXPECT_EQ(store_.resetUnreadable(confirmed()),
              refused(AlarmStoreError::NotUnreadable));
    ASSERT_TRUE(store_.load());
    EXPECT_EQ(store_.resetUnreadable(confirmed()),
              refused(AlarmStoreError::NotUnreadable));
    EXPECT_EQ(kv_.state().writes, 0U);
}

// uses-cert: stamp GOLD E685-7451-90D1-0232
TEST_F(AlarmStoreTest, AResetWritesOnlyAnEmptyTableOfAlarms)
{
    kv_.state().values[StoreKey::Stations] = kNewerBytes;
    ASSERT_FALSE(loadOf(kNewerBytes));

    EXPECT_TRUE(store_.resetUnreadable(confirmed()));

    EXPECT_EQ(store_.condition(), AlarmStoreCondition::Loaded);
    EXPECT_EQ(kv_.state().writes, 1U);
    EXPECT_EQ(kv_.state().values[StoreKey::Alarms], held(store_));
    EXPECT_EQ(kv_.state().values[StoreKey::Stations], kNewerBytes);
}

// uses-cert: stamp GOLD 36DA-4F51-C578-C471
TEST_F(AlarmStoreTest, AFailedResetLeavesTheBytesAndTheCondition)
{
    ASSERT_FALSE(loadOf(kNewerBytes));
    kv_.state().writeFailure = StoreError::WriteFailed;

    EXPECT_EQ(store_.resetUnreadable(confirmed()),
              refused(AlarmStoreError::PersistFailed));

    EXPECT_EQ(store_.condition(), AlarmStoreCondition::Unreadable);
    EXPECT_EQ(kv_.state().values[StoreKey::Alarms], kNewerBytes);
}

// uses-cert: stamp GOLD 5353-7666-8AFD-97B0
TEST_F(AlarmStoreTest, ALoadThatFailsDropsTheTableInRam)
{
    ASSERT_TRUE(store_.load());
    ASSERT_TRUE(store_.add(offAt(kHour)));

    EXPECT_FALSE(loadOf(kNewerBytes));

    EXPECT_TRUE(store_.snapshot().entries().empty());
}

}  // namespace
