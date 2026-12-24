// uses-cert: stamp-file GOLD 281F-C8DC-0714-3D00
/// @file
/// Tests of the last station kept in the playback memory.

#include <gtest/gtest.h>

#include <cstdint>

#include "fake_key_value_store.hpp"
#include "fake_millis_clock.hpp"
#include "playback_test_constants.hpp"
#include "svc/last_station_memory.hpp"
#include "svc/playback_constants.hpp"
#include "svc/playback_memory.hpp"

namespace {

using station_test::FakeKeyValueStore;

// uses-cert: stamp GOLD F867-0EEF-9C72-EEA5
TEST(LastStationMemory, KeepsTheStationAndLeavesVolumeAndSource)
{
    FakeKeyValueStore store;
    svc::PlaybackMemory memory(store);
    svc_test::FakeMillisClock clock;
    svc::LastStationMemory last(memory, clock);
    EXPECT_TRUE(memory.chooseVolume(svc_test::kQuietVolumeDb, svc_test::kBoot));
    EXPECT_TRUE(memory.chooseSource(svc::AudioSource::Dab, svc_test::kBoot));
    EXPECT_TRUE(last.remember(svc_test::kStationKhz));
    EXPECT_EQ(memory.current().lastStation(),
              svc::TuneTarget{svc_test::kStationKhz});
    EXPECT_EQ(memory.current().volume(), svc_test::kQuietVolumeDb);
    EXPECT_EQ(memory.current().source(), svc::AudioSource::Dab);
}

// uses-cert: stamp GOLD 13EF-A8A5-2711-7B2B
TEST(LastStationMemory, TheWriteDelayStartsWhenItIsRemembered)
{
    FakeKeyValueStore store;
    svc::PlaybackMemory memory(store);
    svc_test::FakeMillisClock clock;
    svc::LastStationMemory last(memory, clock);
    clock.set(svc_test::kFirstChangeMs);
    EXPECT_TRUE(last.remember(svc_test::kStationKhz));
    const auto due =
        svc_test::kFirstChangeMs + svc::kPlaybackWriteDelay;
    EXPECT_TRUE(memory.tick(due - svc_test::kOneMs));
    EXPECT_EQ(store.state().writes, 0U);
    EXPECT_TRUE(memory.tick(due));
    EXPECT_EQ(store.state().writes, 1U);
}

// uses-cert: stamp GOLD CF06-FA28-2F06-3BEE
TEST(LastStationMemory, ATargetNoStationCouldHaveIsRefused)
{
    FakeKeyValueStore store;
    svc::PlaybackMemory memory(store);
    svc_test::FakeMillisClock clock;
    svc::LastStationMemory last(memory, clock);
    const auto kept = last.remember(svc_test::kBadStationKhz);
    ASSERT_FALSE(kept.has_value());
    EXPECT_EQ(kept.error(), svc::PlaybackError::OutOfRange);
    EXPECT_FALSE(memory.current().lastStation().has_value());
}

}  // namespace
