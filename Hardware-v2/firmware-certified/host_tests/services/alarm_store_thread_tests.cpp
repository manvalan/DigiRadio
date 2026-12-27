// uses-cert: stamp-file GOLD 8A0E-036C-A944-1C53
/// @file
/// Reads of the alarms while another task changes them; run under TSan too.
#include <gtest/gtest.h>

#include <atomic>
#include <cstddef>
#include <thread>
#include <vector>

#include "alarm_store_values.hpp"
#include "fake_key_value_store.hpp"
#include "svc/alarm_store.hpp"

namespace {

using namespace alarm_test;

/// Fills the table one alarm at a time, then empties it, a few times.
// uses-cert: stamp GOLD 279A-A2EF-21DF-6836
void churn(svc::AlarmStore& store)
{
    for (std::size_t round = 0; round < kCapacity; ++round) {
        for (std::size_t count = 0; count < kCapacity; ++count) {
            EXPECT_TRUE(store.add(offAt(kHour)));
        }
        EXPECT_TRUE(store.replaceAll({}));
    }
}

// uses-cert: stamp GOLD 00E3-5126-F1D4-2038
TEST(AlarmStoreThreads, ReadsWhileTheTableChanges)
{
    station_test::FakeKeyValueStore kv;
    svc::AlarmStore store{kv};
    ASSERT_TRUE(store.load());
    std::atomic<bool> done{false};

    std::thread writer([&store, &done] {
        churn(store);
        done = true;
    });
    while (!done) {
        EXPECT_LE(store.snapshot().entries().size(), kCapacity);
        EXPECT_EQ(store.condition(), svc::AlarmStoreCondition::Loaded);
    }
    writer.join();

    EXPECT_TRUE(store.snapshot().entries().empty());
}

}  // namespace
