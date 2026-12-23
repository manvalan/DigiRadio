// uses-cert: stamp-file GOLD 05D8-4FFE-A36E-06D1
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

// uses-cert: stamp GOLD 530C-9D54-2B1F-BCE4
svc::PlaybackState stateAt(core::VolumeLevel volumeDb)
{
    return *svc::PlaybackState::create(svc_test::kStationKhz, volumeDb,
                                       svc::AudioSource::Dab);
}

/// The listener chooses the station, the source and the volume of stateAt.
// uses-cert: stamp GOLD 6ECE-A192-6129-F52F
void choose(svc::PlaybackMemory& memory, core::VolumeLevel volumeDb,
            core::Instant<core::ms> nowMs) {
    EXPECT_TRUE(memory.chooseStation(svc_test::kStationKhz, nowMs));
    EXPECT_TRUE(memory.chooseSource(svc::AudioSource::Dab, nowMs));
    EXPECT_TRUE(memory.chooseVolume(volumeDb, nowMs));
}

/// Puts the bytes under the playback key.
// uses-cert: stamp GOLD 1279-ABDC-9CDB-74FD
void keep(const FakeKeyValueStore& store, const Bytes& bytes)
{
    store.state().values[svc::StoreKey::Playback] = bytes;
}

/// What the store holds under the playback key.
// uses-cert: stamp GOLD 5327-C190-00EC-0511
Bytes kept(const FakeKeyValueStore& store)
{
    return store.state().values[svc::StoreKey::Playback];
}

/// Ticks and expects no failure and that many writes so far.
// uses-cert: stamp GOLD 9657-0269-FEA7-DC84
void tickExpectingWrites(svc::PlaybackMemory& memory,
                         const FakeKeyValueStore& store,
                         core::Instant<core::ms> nowMs, std::size_t writes) {
    EXPECT_TRUE(memory.tick(nowMs).has_value());
    EXPECT_EQ(store.state().writes, writes);
}

/// Loads a memory from the store and expects that refusal.
// uses-cert: stamp GOLD 3055-80A3-E529-2C33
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

// uses-cert: stamp GOLD 9531-04F9-B270-0CA8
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

// uses-cert: stamp GOLD 4E19-C851-59B7-1FF0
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

// uses-cert: stamp GOLD 4899-B83B-7F6A-79D4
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

// uses-cert: stamp GOLD D454-A3F9-41C7-8FC2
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

// uses-cert: stamp GOLD E96F-F7C8-4F6C-A1D1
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

// uses-cert: stamp GOLD B1F3-5C79-14A6-0A9C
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

// uses-cert: stamp GOLD 9D3F-E55E-73EB-37CC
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

// uses-cert: stamp GOLD 3148-BFAF-771D-EB9F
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

// uses-cert: stamp GOLD DE91-0151-D29D-C445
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

// uses-cert: stamp GOLD DC20-EE2E-10B7-81F3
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
// uses-cert: stamp GOLD 096E-3DC8-E49E-D421
TEST(PlaybackMemory, LoadKeepsALoudVolumeAndDoesNotWrite)
{
    FakeKeyValueStore store;
    keep(store, svc::PlaybackCodec::encode(stateAt(svc_test::kLoudVolumeDb)));
    svc::PlaybackMemory memory(store);
    EXPECT_TRUE(memory.load().has_value());
    EXPECT_TRUE(memory.current() == stateAt(svc_test::kLoudVolumeDb));
    tickExpectingWrites(memory, store, kDueMs, 0);
}

// uses-cert: stamp GOLD 41F8-EF07-D17E-A5AF
TEST(PlaybackMemory, ASavedLoudestVolumeIsStillTheChosenOne)
{
    FakeKeyValueStore store;
    keep(store,
         svc::PlaybackCodec::encode(stateAt(svc_test::kLoudestVolume)));
    svc::PlaybackMemory memory(store);
    EXPECT_TRUE(memory.load().has_value());
    EXPECT_EQ(memory.current().volume(), svc_test::kLoudestVolume);
}

// uses-cert: stamp GOLD 7B34-886A-FF27-CFE8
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

// uses-cert: stamp GOLD EA91-6CCB-0227-147B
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
// uses-cert: stamp GOLD DB29-CADB-7D8C-ED80
void expectOutOfRange(const std::expected<void, svc::PlaybackError>& choice)
{
    ASSERT_FALSE(choice.has_value());
    EXPECT_EQ(choice.error(), svc::PlaybackError::OutOfRange);
}

// uses-cert: stamp GOLD 56DC-6428-A3CF-6ACC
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
