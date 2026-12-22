// uses-cert: stamp-file GOLD 48AB-F578-336D-7AE4
/// @file
/// Tests of the playback memory shared between tasks; run them with TSan.

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <thread>

#include "../services/fake_key_value_store.hpp"
#include "../services/fake_millis_clock.hpp"
#include "../services/playback_test_constants.hpp"
#include "svc/last_station_memory.hpp"
#include "svc/playback_constants.hpp"
#include "svc_shell/locked_playback_memory.hpp"

namespace {

using station_test::FakeKeyValueStore;

/// Chooses alternately two volumes, as the HTTP task would.
// uses-cert: stamp GOLD B5EF-06AE-CEC5-990D
void chooseRepeatedly(svc::IListenerChoice& choice)
{
    for (std::size_t i = 0; i < svc_test::kConcurrentCalls; ++i) {
        const int volume = i % 2 == 0 ? svc_test::kQuietVolumeDb
                                      : svc_test::kOtherVolumeDb;
        EXPECT_TRUE(choice.chooseVolume(volume, svc_test::kFirstChangeMs));
    }
}

/// Ticks and reads, as the services task would.
// uses-cert: stamp GOLD 0883-2029-C3ED-A226
void tickRepeatedly(svc_shell::LockedPlaybackMemory& memory)
{
    const std::uint32_t due =
        svc_test::kFirstChangeMs + svc::kPlaybackWriteDelayMs;
    for (std::size_t i = 0; i < svc_test::kConcurrentCalls; ++i) {
        EXPECT_TRUE(memory.tick(due));
        EXPECT_LE(memory.current().volumeDb(), svc::kStartupVolumeMaxDb);
    }
}

// uses-cert: stamp GOLD C6CE-B0D7-483D-1562
TEST(LockedPlaybackMemory, ChoicesAndTicksOfTwoTasksDoNotRace)
{
    FakeKeyValueStore store;
    svc_shell::LockedPlaybackMemory memory(store);
    std::thread listener([&memory] { chooseRepeatedly(memory); });
    std::thread services([&memory] { tickRepeatedly(memory); });
    listener.join();
    services.join();
    EXPECT_EQ(memory.current().volumeDb(), svc_test::kOtherVolumeDb);
}

/// Recalls the same station again and again, as a preset key would.
// uses-cert: stamp GOLD 923E-E39E-18A2-F326
void recallRepeatedly(svc::ILastStation& last)
{
    for (std::size_t i = 0; i < svc_test::kConcurrentCalls; ++i) {
        EXPECT_TRUE(last.remember(svc_test::kStationKhz));
    }
}

// uses-cert: stamp GOLD 325F-D94C-1902-EF2D
TEST(LockedPlaybackMemory, RecallsAndTicksOfTwoTasksDoNotRace)
{
    FakeKeyValueStore store;
    svc_shell::LockedPlaybackMemory memory(store);
    const svc_test::FakeMillisClock clock;
    svc::LastStationMemory last(memory, clock);
    std::thread recaller([&last] { recallRepeatedly(last); });
    std::thread services([&memory] { tickRepeatedly(memory); });
    recaller.join();
    services.join();
    EXPECT_EQ(memory.current().lastStation(),
              svc::TuneTarget{svc_test::kStationKhz});
}

// uses-cert: stamp GOLD C087-BEF5-A84B-9460
TEST(LockedPlaybackMemory, DelegatesToTheMemory)
{
    FakeKeyValueStore store;
    svc_shell::LockedPlaybackMemory memory(store);
    EXPECT_TRUE(memory.load());
    EXPECT_EQ(memory.status().load, svc::PlaybackLoad::Empty);
    EXPECT_TRUE(memory.chooseStation(svc_test::kStationKhz,
                                     svc_test::kFirstChangeMs));
    EXPECT_TRUE(memory.chooseSource(svc::AudioSource::Dab,
                                    svc_test::kFirstChangeMs));
    EXPECT_TRUE(memory.tick(svc_test::kFirstChangeMs +
                            svc::kPlaybackWriteDelayMs));
    EXPECT_EQ(memory.status().write, svc::PlaybackWrite::Written);
    EXPECT_EQ(store.state().writes, 1U);
}

}  // namespace
