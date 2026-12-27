// uses-cert: stamp-file GOLD C6AB-100E-7D51-E780
/// @file
/// Tests of replacing the saved table of alarms with one write.
#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "alarm_store_values.hpp"
#include "fake_key_value_store.hpp"
#include "svc/alarm_schedule_codec.hpp"
#include "svc/alarm_store.hpp"

namespace {

using namespace alarm_test;
using station_test::FakeKeyValueStore;
using svc::Alarm;
using svc::AlarmStore;
using svc::AlarmStoreError;
using svc::StoreError;
using svc::StoreKey;
using Bytes = std::vector<std::uint8_t>;

/// The bytes of the table held by the store.
// uses-cert: stamp GOLD DF63-5B3A-89B2-5B0B
Bytes held(const AlarmStore& store)
{
    return svc::AlarmScheduleCodec::encode(store.snapshot());
}

/// The identities of the table, first to last.
// uses-cert: stamp GOLD 5643-692C-3674-2A29
std::vector<std::uint32_t> idsOf(const AlarmStore& store)
{
    std::vector<std::uint32_t> ids;
    const svc::AlarmSchedule table = store.snapshot();
    for (const auto& entry : table.entries()) {
        ids.push_back(entry.id.value());
    }
    return ids;
}

/// Fixture: loaded alarms holding one row, one write done.
// uses-cert: stamp GOLD F30C-AA6B-8B45-2D91
class AlarmStoreReplaceAll : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD E8DE-7377-D169-890A
    void SetUp() override
    {
        ASSERT_TRUE(store_.load());
        ASSERT_TRUE(store_.add(offAt(kHour)));
    }

    /// The writes made after the set up.
    // uses-cert: stamp GOLD 3419-BE98-6348-F10B
    std::size_t writes() const { return kv_.state().writes - 1; }

    FakeKeyValueStore kv_;
    AlarmStore store_{kv_};
};

// uses-cert: stamp GOLD A76C-883F-2912-81F7
TEST_F(AlarmStoreReplaceAll, WritesTheWholeNewTableOnce)
{
    const std::vector<Alarm> alarms{offAt(1), offAt(kHour), offAt(2)};

    EXPECT_TRUE(store_.replaceAll(alarms));

    EXPECT_EQ(writes(), 1U);
    EXPECT_EQ(kv_.state().values[StoreKey::Alarms], held(store_));
    EXPECT_EQ(idsOf(store_), (std::vector<std::uint32_t>{2, 1, kThirdId}));
}

// uses-cert: stamp GOLD BE93-0A76-9AE3-0A3E
TEST_F(AlarmStoreReplaceAll, AnEmptyListEmptiesTheTableWithOneWrite)
{
    EXPECT_TRUE(store_.replaceAll({}));

    EXPECT_EQ(writes(), 1U);
    EXPECT_TRUE(store_.snapshot().entries().empty());
}

// uses-cert: stamp GOLD 3EF6-63B2-5CC8-3652
TEST_F(AlarmStoreReplaceAll, TooManyAlarmsWriteNothing)
{
    const Bytes before = held(store_);
    const std::vector<Alarm> nine(kCapacity + 1, offAt(1));

    EXPECT_EQ(store_.replaceAll(nine), refused(AlarmStoreError::Full));

    EXPECT_EQ(writes(), 0U);
    EXPECT_EQ(held(store_), before);
}

// uses-cert: stamp GOLD A39A-539B-68C9-40CC
TEST_F(AlarmStoreReplaceAll, AFailedWriteKeepsTheOldList)
{
    const Bytes before = held(store_);
    kv_.state().writeFailure = StoreError::WriteFailed;
    const std::vector<Alarm> alarms{offAt(1)};

    EXPECT_EQ(store_.replaceAll(alarms),
              refused(AlarmStoreError::PersistFailed));

    EXPECT_EQ(writes(), 1U);
    EXPECT_EQ(held(store_), before);
    EXPECT_EQ(kv_.state().values[StoreKey::Alarms], before);
}

// uses-cert: stamp GOLD 908A-84E8-F70B-567F
TEST_F(AlarmStoreReplaceAll, IsRefusedUnlessLoaded)
{
    AlarmStore other{kv_};
    const std::vector<Alarm> alarms{offAt(1)};
    EXPECT_EQ(other.replaceAll(alarms), refused(AlarmStoreError::NotLoaded));

    kv_.state().values[StoreKey::Alarms] = {kFutureVersion};
    ASSERT_FALSE(other.load());
    EXPECT_EQ(other.replaceAll(alarms), refused(AlarmStoreError::Unreadable));

    EXPECT_EQ(writes(), 0U);
}

}  // namespace
