// uses-cert: stamp-file GOLD 16F0-E639-DE04-702E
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

// uses-cert: stamp GOLD 3925-0921-009C-3C8E
TEST(LastStationMemory, KeepsTheStationAndLeavesVolumeAndSource)
{
    FakeKeyValueStore store;
    svc::PlaybackMemory memory(store);
    svc_test::FakeMillisClock clock;
    svc::LastStationMemory last(memory, clock);
    EXPECT_TRUE(memory.chooseVolume(svc_test::kQuietVolumeDb, 0));
    EXPECT_TRUE(memory.chooseSource(svc::AudioSource::Dab, 0));
    EXPECT_TRUE(last.remember(svc_test::kStationKhz));
    EXPECT_EQ(memory.current().lastStation(),
              svc::TuneTarget{svc_test::kStationKhz});
    EXPECT_EQ(memory.current().volumeDb(), svc_test::kQuietVolumeDb);
    EXPECT_EQ(memory.current().source(), svc::AudioSource::Dab);
}

// uses-cert: stamp GOLD B710-BA90-3CF9-CFB4
TEST(LastStationMemory, TheWriteDelayStartsWhenItIsRemembered)
{
    FakeKeyValueStore store;
    svc::PlaybackMemory memory(store);
    svc_test::FakeMillisClock clock;
    svc::LastStationMemory last(memory, clock);
    clock.set(svc_test::kFirstChangeMs);
    EXPECT_TRUE(last.remember(svc_test::kStationKhz));
    const std::uint32_t due =
        svc_test::kFirstChangeMs + svc::kPlaybackWriteDelayMs;
    EXPECT_TRUE(memory.tick(due - 1));
    EXPECT_EQ(store.state().writes, 0U);
    EXPECT_TRUE(memory.tick(due));
    EXPECT_EQ(store.state().writes, 1U);
}

// uses-cert: stamp GOLD 5944-6647-8BD0-1403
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
