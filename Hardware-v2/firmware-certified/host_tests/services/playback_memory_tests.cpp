// uses-cert: stamp-file GOLD 5701-CCBE-2AB1-F67E
/// @file
/// Tests of the delayed saving of the playback state.

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <type_traits>
#include <vector>

#include "fake_key_value_store.hpp"
#include "playback_test_constants.hpp"
#include "svc/playback_codec.hpp"
#include "svc/playback_constants.hpp"
#include "svc/playback_memory.hpp"
#include "svc/playback_state.hpp"

namespace {

using station_test::FakeKeyValueStore;
using Bytes = std::vector<std::uint8_t>;

/// Time at which the first change is due.
constexpr auto kDueMs =
    svc_test::kFirstChangeMs + svc::kPlaybackWriteDelay;

// uses-cert: stamp GOLD AE6D-89A9-3710-1ED9
svc::PlaybackState stateAt(core::VolumeLevel volumeDb)
{
    return *svc::PlaybackState::create(svc_test::kStationKhz, volumeDb,
                                       svc::AudioSource::Dab);
}

/// The listener chooses the station, the source and the volume of stateAt.
// uses-cert: stamp GOLD C277-17F0-4C04-02C9
void choose(svc::PlaybackMemory& memory, core::VolumeLevel volumeDb,
            core::Instant<core::ms> nowMs) {
    EXPECT_TRUE(memory.chooseStation(svc_test::kStationKhz, nowMs));
    EXPECT_TRUE(memory.chooseSource(svc::AudioSource::Dab, nowMs));
    EXPECT_TRUE(memory.chooseVolume(volumeDb, nowMs));
}

/// Puts the bytes under the playback key.
// uses-cert: stamp GOLD 3EFA-6E53-86D9-EB1F
void keep(const FakeKeyValueStore& store, const Bytes& bytes)
{
    store.state().values[svc::StoreKey::Playback] = bytes;
}

/// What the store holds under the playback key.
// uses-cert: stamp GOLD 560B-1E4D-5EC3-5C26
Bytes kept(const FakeKeyValueStore& store)
{
    return store.state().values[svc::StoreKey::Playback];
}

/// Ticks and expects no failure and that many writes so far.
// uses-cert: stamp GOLD 5F56-4B26-B28C-D9CA
void tickExpectingWrites(svc::PlaybackMemory& memory,
                         const FakeKeyValueStore& store,
                         core::Instant<core::ms> nowMs, std::size_t writes) {
    EXPECT_TRUE(memory.tick(nowMs).has_value());
    EXPECT_EQ(store.state().writes, writes);
}

/// Loads a memory from the store and expects that refusal.
// uses-cert: stamp GOLD E680-8000-CCCC-DDA9
void expectRefused(FakeKeyValueStore& store, svc::PlaybackLoadError error,
                   svc::PlaybackLoad condition)
{
    svc::PlaybackMemory memory(store);
    const auto loaded = memory.load();
    ASSERT_FALSE(loaded.has_value());
    EXPECT_EQ(loaded.error(), error);
    EXPECT_EQ(memory.status().load, condition);
    EXPECT_TRUE(memory.current() == svc::PlaybackState::defaults());
    EXPECT_EQ(store.state().writes, 0U);
}

// uses-cert: stamp GOLD C6BC-886C-6560-DD92
TEST(PlaybackMemory, AChangeIsSeenAtOnceAndNotWritten)
{
    FakeKeyValueStore store;
    svc::PlaybackMemory memory(store);
    EXPECT_TRUE(memory.current() == svc::PlaybackState::defaults());
    EXPECT_EQ(memory.status(), svc::PlaybackStatus{});
    choose(memory, svc_test::kQuietVolumeDb, svc_test::kFirstChangeMs);
    EXPECT_TRUE(memory.current() == stateAt(svc_test::kQuietVolumeDb));
    EXPECT_EQ(store.state().writes, 0U);
}

// uses-cert: stamp GOLD CF1C-0631-BDAA-3CF3
TEST(PlaybackMemory, WritesOnlyAfterTheDelayAndOnlyOnce)
{
    FakeKeyValueStore store;
    svc::PlaybackMemory memory(store);
    choose(memory, svc_test::kQuietVolumeDb, svc_test::kFirstChangeMs);
    tickExpectingWrites(memory, store, kDueMs - svc_test::kOneMs, 0);
    tickExpectingWrites(memory, store, kDueMs, 1);
    tickExpectingWrites(memory, store, kDueMs + svc::kPlaybackWriteDelay, 1);
    EXPECT_EQ(memory.status().write, svc::PlaybackWrite::Written);
    EXPECT_EQ(kept(store), svc::PlaybackCodec::encode(
                               stateAt(svc_test::kQuietVolumeDb)));
}

// uses-cert: stamp GOLD 33E1-FBA4-C0BD-1DF7
TEST(PlaybackMemory, CloseChangesGiveOneWriteAfterTheLast)
{
    FakeKeyValueStore store;
    svc::PlaybackMemory memory(store);
    const auto last =
        svc_test::kFirstChangeMs + svc_test::kShortGapMs;
    choose(memory, svc_test::kQuietVolumeDb, svc_test::kFirstChangeMs);
    choose(memory, svc_test::kOtherVolumeDb, last);
    tickExpectingWrites(memory, store, kDueMs, 0);
    tickExpectingWrites(memory, store, last + svc::kPlaybackWriteDelay, 1);
    EXPECT_EQ(kept(store), svc::PlaybackCodec::encode(
                               stateAt(svc_test::kOtherVolumeDb)));
}

// uses-cert: stamp GOLD 34DC-07F3-ADEF-DBA6
TEST(PlaybackMemory, TheDelayHoldsAcrossTheCounterWrap)
{
    FakeKeyValueStore store;
    svc::PlaybackMemory memory(store);
    choose(memory, svc_test::kQuietVolumeDb, svc_test::kNearWrapMs);
    const auto due =
        svc_test::kNearWrapMs + svc::kPlaybackWriteDelay;
    ASSERT_GT(due, svc_test::kNearWrapMs);
    tickExpectingWrites(memory, store, due - svc_test::kOneMs, 0);
    tickExpectingWrites(memory, store, due, 1);
}

// uses-cert: stamp GOLD 6D51-289D-1FCE-1877
TEST(PlaybackMemory, AnEqualStateIsNotAChange)
{
    FakeKeyValueStore store;
    svc::PlaybackMemory memory(store);
    EXPECT_TRUE(memory.chooseVolume(svc::kDefaultVolume,
                                    svc_test::kFirstChangeMs));
    EXPECT_TRUE(memory.chooseSource(svc::AudioSource::Fm,
                                    svc_test::kFirstChangeMs));
    tickExpectingWrites(memory, store, kDueMs, 0);
}

// uses-cert: stamp GOLD FE6D-1C0F-B37C-ED22
TEST(PlaybackMemory, AFailedWriteIsRetriedAfterAnotherWholeDelay)
{
    FakeKeyValueStore store;
    store.state().writeFailure = svc::StoreError::WriteFailed;
    svc::PlaybackMemory memory(store);
    choose(memory, svc_test::kQuietVolumeDb, svc_test::kFirstChangeMs);
    const auto failed = memory.tick(kDueMs);
    ASSERT_FALSE(failed.has_value());
    EXPECT_EQ(failed.error(), svc::StoreError::WriteFailed);
    EXPECT_EQ(memory.status().write, svc::PlaybackWrite::Failed);
    store.state().writeFailure.reset();
    tickExpectingWrites(
        memory, store, kDueMs + svc::kPlaybackWriteDelay - svc_test::kOneMs, 1);
    tickExpectingWrites(memory, store, kDueMs + svc::kPlaybackWriteDelay, 2);
    EXPECT_EQ(memory.status().write, svc::PlaybackWrite::Written);
}

// uses-cert: stamp GOLD 0C3D-730B-22D7-6992
TEST(PlaybackMemory, ARestartFindsTheLastWrittenState)
{
    FakeKeyValueStore store;
    svc::PlaybackMemory memory(store);
    choose(memory, svc_test::kQuietVolumeDb, svc_test::kFirstChangeMs);
    tickExpectingWrites(memory, store, kDueMs, 1);
    choose(memory, svc_test::kOtherVolumeDb, kDueMs);
    svc::PlaybackMemory rebooted(store);
    EXPECT_TRUE(rebooted.load().has_value());
    EXPECT_EQ(rebooted.status().load, svc::PlaybackLoad::Loaded);
    EXPECT_TRUE(rebooted.current() == stateAt(svc_test::kQuietVolumeDb));
}

// uses-cert: stamp GOLD 4C1E-AEBD-75E4-6692
TEST(PlaybackMemory, AnAbsentKeyGivesTheDefaults)
{
    FakeKeyValueStore store;
    svc::PlaybackMemory memory(store);
    choose(memory, svc_test::kOtherVolumeDb, svc_test::kFirstChangeMs);
    EXPECT_TRUE(memory.load().has_value());
    EXPECT_EQ(memory.status().load, svc::PlaybackLoad::Empty);
    EXPECT_TRUE(memory.current() == svc::PlaybackState::defaults());
    tickExpectingWrites(memory, store, kDueMs, 0);
}

// uses-cert: stamp GOLD ACAB-AB8C-46D1-3A03
TEST(PlaybackMemory, AStoreThatCannotBeReadIsReported)
{
    FakeKeyValueStore store;
    store.state().readFailure = svc::StoreError::ReadFailed;
    expectRefused(store, svc::PlaybackLoadError::ReadFailed,
                  svc::PlaybackLoad::ReadFailed);
    store.state().readFailure = svc::StoreError::TooLarge;
    expectRefused(store, svc::PlaybackLoadError::Corrupt,
                  svc::PlaybackLoad::Corrupt);
}

// uses-cert: stamp GOLD 986C-5948-2637-2D4D
TEST(PlaybackMemory, UnusableBytesAreReported)
{
    FakeKeyValueStore store;
    Bytes bytes = svc::PlaybackCodec::encode(
        stateAt(svc_test::kQuietVolumeDb));
    bytes.back() ^= 1;
    keep(store, bytes);
    expectRefused(store, svc::PlaybackLoadError::Corrupt,
                  svc::PlaybackLoad::Corrupt);
    bytes[svc::kPlaybackVersionOffset] = svc_test::kUnknownVersion;
    keep(store, bytes);
    expectRefused(store, svc::PlaybackLoadError::UnknownVersion,
                  svc::PlaybackLoad::UnknownVersion);
}

/// The start-up ceiling is applied where the volume is set, so that what
/// the listener chose is still there to climb back to.
// uses-cert: stamp GOLD 941B-9B0C-DE96-E0C7
TEST(PlaybackMemory, LoadKeepsALoudVolumeAndDoesNotWrite)
{
    FakeKeyValueStore store;
    keep(store, svc::PlaybackCodec::encode(stateAt(svc_test::kLoudVolumeDb)));
    svc::PlaybackMemory memory(store);
    EXPECT_TRUE(memory.load().has_value());
    EXPECT_TRUE(memory.current() == stateAt(svc_test::kLoudVolumeDb));
    tickExpectingWrites(memory, store, kDueMs, 0);
}

// uses-cert: stamp GOLD D652-EF49-2862-3ED3
TEST(PlaybackMemory, ASavedLoudestVolumeIsStillTheChosenOne)
{
    FakeKeyValueStore store;
    keep(store,
         svc::PlaybackCodec::encode(stateAt(svc_test::kLoudestVolume)));
    svc::PlaybackMemory memory(store);
    EXPECT_TRUE(memory.load().has_value());
    EXPECT_EQ(memory.current().volume(), svc_test::kLoudestVolume);
}

// uses-cert: stamp GOLD 6714-6940-BE94-A592
TEST(PlaybackMemory, TheStateIsKeptUnderThePlaybackKey)
{
    FakeKeyValueStore store;
    svc::PlaybackMemory memory(store);
    choose(memory, svc_test::kQuietVolumeDb, svc_test::kFirstChangeMs);
    tickExpectingWrites(memory, store, kDueMs, 1);
    ASSERT_EQ(store.state().values.size(), 1U);
    EXPECT_EQ(store.state().values.begin()->first,
              svc::StoreKey::Playback);
}

// Who only reads cannot record a choice (C12).
static_assert(!std::is_convertible_v<svc::IPlaybackView*,
                                     svc::IListenerChoice*>);

// uses-cert: stamp GOLD 0311-40DA-DF4D-5F77
TEST(PlaybackMemory, AChoiceIsSeenThroughTheView)
{
    FakeKeyValueStore store;
    svc::PlaybackMemory memory(store);
    const svc::IPlaybackView& view = memory;
    EXPECT_TRUE(memory.chooseVolume(svc_test::kQuietVolumeDb,
                                    svc_test::kFirstChangeMs));
    EXPECT_EQ(view.current().volume(), svc_test::kQuietVolumeDb);
    EXPECT_EQ(view.status(), svc::PlaybackStatus{});
}

/// Expects the choice to be refused as out of range.
// uses-cert: stamp GOLD 8DF9-1ECE-E817-252D
void expectOutOfRange(const std::expected<void, svc::PlaybackError>& choice)
{
    ASSERT_FALSE(choice.has_value());
    EXPECT_EQ(choice.error(), svc::PlaybackError::OutOfRange);
}

// uses-cert: stamp GOLD FF95-FF35-C5E7-906C
TEST(PlaybackMemory, AChoiceOutsideTheLimitsChangesNothing)
{
    FakeKeyValueStore store;
    svc::PlaybackMemory memory(store);
    const auto now = svc_test::kFirstChangeMs;
    expectOutOfRange(memory.chooseStation(svc_test::kBadStationKhz, now));
    expectOutOfRange(memory.chooseSource(
        static_cast<svc::AudioSource>(svc_test::kUnknownSourceByte), now));
    EXPECT_TRUE(memory.current() == svc::PlaybackState::defaults());
    tickExpectingWrites(memory, store, kDueMs, 0);
}

}  // namespace
