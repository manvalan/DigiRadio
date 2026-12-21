// uses-cert: stamp-file GOLD BF9E-3818-1CD7-A19F
/// @file
/// Tests of the delayed saving of the playback state.

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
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
constexpr std::uint32_t kDueMs =
    svc_test::kFirstChangeMs + svc::kPlaybackWriteDelayMs;

// uses-cert: stamp GOLD DD4D-17FF-B9E2-94A1
svc::PlaybackState stateAt(int volumeDb)
{
    return *svc::PlaybackState::create(svc_test::kStationKhz, volumeDb,
                                       svc::AudioSource::Dab);
}

/// Puts the bytes under the playback key.
// uses-cert: stamp GOLD 28EC-1218-C375-D9BB
void keep(const FakeKeyValueStore& store, const Bytes& bytes)
{
    store.state().values[svc::kPlaybackKey] = bytes;
}

/// What the store holds under the playback key.
// uses-cert: stamp GOLD 29D9-C208-00F6-76C2
Bytes kept(const FakeKeyValueStore& store)
{
    return store.state().values[svc::kPlaybackKey];
}

/// Ticks and expects no failure and that many writes so far.
// uses-cert: stamp GOLD CDA3-2244-FBC7-49B5
void tickExpectingWrites(svc::PlaybackMemory& memory,
                         const FakeKeyValueStore& store, std::uint32_t nowMs,
                         std::size_t writes)
{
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

// uses-cert: stamp GOLD 8723-7AA6-DD59-175E
TEST(PlaybackMemory, AChangeIsSeenAtOnceAndNotWritten)
{
    FakeKeyValueStore store;
    svc::PlaybackMemory memory(store);
    EXPECT_TRUE(memory.current() == svc::PlaybackState::defaults());
    EXPECT_EQ(memory.status(), svc::PlaybackStatus{});
    memory.change(stateAt(svc_test::kQuietVolumeDb), svc_test::kFirstChangeMs);
    EXPECT_TRUE(memory.current() == stateAt(svc_test::kQuietVolumeDb));
    EXPECT_EQ(store.state().writes, 0U);
}

// uses-cert: stamp GOLD 077E-0ABC-967E-84B7
TEST(PlaybackMemory, WritesOnlyAfterTheDelayAndOnlyOnce)
{
    FakeKeyValueStore store;
    svc::PlaybackMemory memory(store);
    memory.change(stateAt(svc_test::kQuietVolumeDb), svc_test::kFirstChangeMs);
    tickExpectingWrites(memory, store, kDueMs - 1, 0);
    tickExpectingWrites(memory, store, kDueMs, 1);
    tickExpectingWrites(memory, store, kDueMs + svc::kPlaybackWriteDelayMs, 1);
    EXPECT_EQ(memory.status().write, svc::PlaybackWrite::Written);
    EXPECT_EQ(kept(store), svc::PlaybackCodec::encode(
                               stateAt(svc_test::kQuietVolumeDb)));
}

// uses-cert: stamp GOLD 508B-E242-CCB3-1AA2
TEST(PlaybackMemory, CloseChangesGiveOneWriteAfterTheLast)
{
    FakeKeyValueStore store;
    svc::PlaybackMemory memory(store);
    const std::uint32_t last =
        svc_test::kFirstChangeMs + svc_test::kShortGapMs;
    memory.change(stateAt(svc_test::kQuietVolumeDb), svc_test::kFirstChangeMs);
    memory.change(stateAt(svc_test::kOtherVolumeDb), last);
    tickExpectingWrites(memory, store, kDueMs, 0);
    tickExpectingWrites(memory, store, last + svc::kPlaybackWriteDelayMs, 1);
    EXPECT_EQ(kept(store), svc::PlaybackCodec::encode(
                               stateAt(svc_test::kOtherVolumeDb)));
}

// uses-cert: stamp GOLD ABB2-5979-137D-4138
TEST(PlaybackMemory, TheDelayHoldsAcrossTheCounterWrap)
{
    FakeKeyValueStore store;
    svc::PlaybackMemory memory(store);
    memory.change(stateAt(svc_test::kQuietVolumeDb), svc_test::kNearWrapMs);
    const std::uint32_t due =
        svc_test::kNearWrapMs + svc::kPlaybackWriteDelayMs;
    ASSERT_LT(due, svc_test::kNearWrapMs);
    tickExpectingWrites(memory, store, due - 1, 0);
    tickExpectingWrites(memory, store, due, 1);
}

// uses-cert: stamp GOLD 633E-E10D-F63C-B4AA
TEST(PlaybackMemory, AnEqualStateIsNotAChange)
{
    FakeKeyValueStore store;
    svc::PlaybackMemory memory(store);
    memory.change(svc::PlaybackState::defaults(), svc_test::kFirstChangeMs);
    tickExpectingWrites(memory, store, kDueMs, 0);
}

// uses-cert: stamp GOLD 73D7-EEDB-3A47-9362
TEST(PlaybackMemory, AFailedWriteIsRetriedAfterAnotherWholeDelay)
{
    FakeKeyValueStore store;
    store.state().writeFailure = svc::StoreError::WriteFailed;
    svc::PlaybackMemory memory(store);
    memory.change(stateAt(svc_test::kQuietVolumeDb), svc_test::kFirstChangeMs);
    const auto failed = memory.tick(kDueMs);
    ASSERT_FALSE(failed.has_value());
    EXPECT_EQ(failed.error(), svc::StoreError::WriteFailed);
    EXPECT_EQ(memory.status().write, svc::PlaybackWrite::Failed);
    store.state().writeFailure.reset();
    tickExpectingWrites(memory, store,
                        kDueMs + svc::kPlaybackWriteDelayMs - 1, 1);
    tickExpectingWrites(memory, store, kDueMs + svc::kPlaybackWriteDelayMs, 2);
    EXPECT_EQ(memory.status().write, svc::PlaybackWrite::Written);
}

// uses-cert: stamp GOLD 87D1-0A6B-4AAD-3239
TEST(PlaybackMemory, ARestartFindsTheLastWrittenState)
{
    FakeKeyValueStore store;
    svc::PlaybackMemory memory(store);
    memory.change(stateAt(svc_test::kQuietVolumeDb), svc_test::kFirstChangeMs);
    tickExpectingWrites(memory, store, kDueMs, 1);
    memory.change(stateAt(svc_test::kOtherVolumeDb), kDueMs);
    svc::PlaybackMemory rebooted(store);
    EXPECT_TRUE(rebooted.load().has_value());
    EXPECT_EQ(rebooted.status().load, svc::PlaybackLoad::Loaded);
    EXPECT_TRUE(rebooted.current() == stateAt(svc_test::kQuietVolumeDb));
}

// uses-cert: stamp GOLD 7C81-4709-9202-FC6E
TEST(PlaybackMemory, AnAbsentKeyGivesTheDefaults)
{
    FakeKeyValueStore store;
    svc::PlaybackMemory memory(store);
    memory.change(stateAt(svc_test::kOtherVolumeDb), svc_test::kFirstChangeMs);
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

// uses-cert: stamp GOLD 566D-ECB8-A9BA-0A75
TEST(PlaybackMemory, LoadLimitsALoudVolumeAndDoesNotWrite)
{
    FakeKeyValueStore store;
    keep(store, svc::PlaybackCodec::encode(stateAt(svc_test::kLoudVolumeDb)));
    svc::PlaybackMemory memory(store);
    EXPECT_TRUE(memory.load().has_value());
    EXPECT_TRUE(memory.current() == stateAt(svc::kStartupVolumeMaxDb));
    tickExpectingWrites(memory, store, kDueMs, 0);
}

// uses-cert: stamp GOLD 4762-CDDF-E086-86ED
TEST(PlaybackMemory, TheStateIsKeptUnderThePlaybackKey)
{
    FakeKeyValueStore store;
    svc::PlaybackMemory memory(store);
    memory.change(stateAt(svc_test::kQuietVolumeDb), svc_test::kFirstChangeMs);
    tickExpectingWrites(memory, store, kDueMs, 1);
    ASSERT_EQ(store.state().values.size(), 1U);
    EXPECT_EQ(store.state().values.begin()->first,
              std::string("playback"));
}

}  // namespace
