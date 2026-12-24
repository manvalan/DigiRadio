// uses-cert: stamp-file GOLD 0119-A40B-7F11-D7BF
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
// uses-cert: stamp GOLD 74F5-CC6A-F725-A252
void chooseRepeatedly(svc::IListenerChoice& choice)
{
    for (std::size_t i = 0; i < svc_test::kConcurrentCalls; ++i) {
        const auto volume = i % 2 == 0 ? svc_test::kQuietVolumeDb
                                      : svc_test::kOtherVolumeDb;
        EXPECT_TRUE(choice.chooseVolume(volume, svc_test::kFirstChangeMs));
    }
}

/// Ticks and reads, as the services task would.
// uses-cert: stamp GOLD 9463-4F3B-3D09-29A4
void tickRepeatedly(svc_shell::LockedPlaybackMemory& memory)
{
    const auto due =
        svc_test::kFirstChangeMs + svc::kPlaybackWriteDelay;
    for (std::size_t i = 0; i < svc_test::kConcurrentCalls; ++i) {
        EXPECT_TRUE(memory.tick(due));
        EXPECT_LE(memory.current().volume(), svc::kStartupVolumeMax);
    }
}

// uses-cert: stamp GOLD 4232-D08D-D5BD-125C
TEST(LockedPlaybackMemory, ChoicesAndTicksOfTwoTasksDoNotRace)
{
    FakeKeyValueStore store;
    svc_shell::LockedPlaybackMemory memory(store);
    std::thread listener([&memory] { chooseRepeatedly(memory); });
    std::thread services([&memory] { tickRepeatedly(memory); });
    listener.join();
    services.join();
    EXPECT_EQ(memory.current().volume(), svc_test::kOtherVolumeDb);
}

/// Recalls the same station again and again, as a preset key would.
// uses-cert: stamp GOLD 597D-A43E-6B32-0ECD
void recallRepeatedly(svc::ILastStation& last)
{
    for (std::size_t i = 0; i < svc_test::kConcurrentCalls; ++i) {
        EXPECT_TRUE(last.remember(svc_test::kStationKhz));
    }
}

// uses-cert: stamp GOLD D562-0D7B-A38D-19D6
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

// uses-cert: stamp GOLD 6FA4-26C8-EE1D-B6B3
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
                            svc::kPlaybackWriteDelay));
    EXPECT_EQ(memory.status().write, svc::PlaybackWrite::Written);
    EXPECT_EQ(store.state().writes, 1U);
}

}  // namespace
