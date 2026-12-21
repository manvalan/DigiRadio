// uses-cert: stamp-file GOLD 9324-72BB-7CFA-4DAD
/// @file
/// Tests of the delayed saving of the playback state.

#include <gtest/gtest.h>

#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#include "playback_test_constants.hpp"
#include "svc/playback_codec.hpp"
#include "svc/playback_constants.hpp"
#include "svc/playback_memory.hpp"
#include "svc/playback_state.hpp"

namespace {

/// Keeps what is written; refuses the first failuresLeft writes.
// uses-cert: stamp GOLD 5836-38B5-C3B2-BEB5
class RecordingSink : public svc::IPlaybackSink {
public:
    // uses-cert: stamp GOLD B99F-9B39-36E0-E65E
    std::expected<void, svc::PlaybackError> write(
        std::span<const std::uint8_t> bytes) override
    {
        ++attempts;
        if (failuresLeft > 0) {
            --failuresLeft;
            return std::unexpected(svc::PlaybackError::WriteFailed);
        }
        saved.emplace(bytes.begin(), bytes.end());
        return {};
    }

    std::optional<std::vector<std::uint8_t>> saved;
    int attempts = 0;
    int failuresLeft = 0;
};

// uses-cert: stamp GOLD 64E0-9EDD-CAE5-2FEE
svc::PlaybackState stateAt(int volumeDb)
{
    return *svc::PlaybackState::create(svc_test::kStationIndex, volumeDb,
                                       svc::AudioSource::Dab);
}

// uses-cert: stamp GOLD 8E51-1B33-7068-985D
TEST(PlaybackMemory, AChangeIsSeenAtOnceAndNotWritten)
{
    RecordingSink sink;
    svc::PlaybackMemory memory(sink);
    EXPECT_TRUE(memory.current() == svc::PlaybackState::defaults());
    memory.change(stateAt(svc_test::kQuietVolumeDb), svc_test::kFirstChangeMs);
    EXPECT_TRUE(memory.current() == stateAt(svc_test::kQuietVolumeDb));
    EXPECT_EQ(sink.attempts, 0);
}

// uses-cert: stamp GOLD 501B-2CC7-FFE7-F696
TEST(PlaybackMemory, WritesOnlyAfterTheDelayAndOnlyOnce)
{
    RecordingSink sink;
    svc::PlaybackMemory memory(sink);
    memory.change(stateAt(svc_test::kQuietVolumeDb), svc_test::kFirstChangeMs);
    const std::uint32_t due =
        svc_test::kFirstChangeMs + svc::kPlaybackWriteDelayMs;
    memory.tick(due - 1);
    EXPECT_EQ(sink.attempts, 0);
    memory.tick(due);
    memory.tick(due + svc::kPlaybackWriteDelayMs);
    EXPECT_EQ(sink.attempts, 1);
    EXPECT_EQ(sink.saved,
              svc::PlaybackCodec::encode(stateAt(svc_test::kQuietVolumeDb)));
}

// uses-cert: stamp GOLD 6F60-80B6-06B0-58DF
TEST(PlaybackMemory, CloseChangesGiveOneWriteAfterTheLast)
{
    RecordingSink sink;
    svc::PlaybackMemory memory(sink);
    const std::uint32_t last =
        svc_test::kFirstChangeMs + svc_test::kShortGapMs;
    memory.change(stateAt(svc_test::kQuietVolumeDb), svc_test::kFirstChangeMs);
    memory.change(stateAt(svc_test::kOtherVolumeDb), last);
    memory.tick(svc_test::kFirstChangeMs + svc::kPlaybackWriteDelayMs);
    EXPECT_EQ(sink.attempts, 0);
    memory.tick(last + svc::kPlaybackWriteDelayMs);
    EXPECT_EQ(sink.attempts, 1);
    EXPECT_EQ(sink.saved,
              svc::PlaybackCodec::encode(stateAt(svc_test::kOtherVolumeDb)));
}

// uses-cert: stamp GOLD 2DC4-2F28-8BA0-A64E
TEST(PlaybackMemory, TheDelayHoldsAcrossTheCounterWrap)
{
    RecordingSink sink;
    svc::PlaybackMemory memory(sink);
    memory.change(stateAt(svc_test::kQuietVolumeDb), svc_test::kNearWrapMs);
    const std::uint32_t due =
        svc_test::kNearWrapMs + svc::kPlaybackWriteDelayMs;
    ASSERT_LT(due, svc_test::kNearWrapMs);
    memory.tick(due - 1);
    EXPECT_EQ(sink.attempts, 0);
    memory.tick(due);
    EXPECT_EQ(sink.attempts, 1);
}

// uses-cert: stamp GOLD 3EFB-C64F-5897-0F2E
TEST(PlaybackMemory, AnEqualStateIsNotAChange)
{
    RecordingSink sink;
    svc::PlaybackMemory memory(sink);
    memory.change(svc::PlaybackState::defaults(), svc_test::kFirstChangeMs);
    memory.tick(svc_test::kFirstChangeMs + svc::kPlaybackWriteDelayMs);
    EXPECT_EQ(sink.attempts, 0);
}

// uses-cert: stamp GOLD 1BC0-7D61-BEC3-394E
TEST(PlaybackMemory, AFailedWriteIsRetriedAfterAnotherWholeDelay)
{
    RecordingSink sink;
    sink.failuresLeft = 1;
    svc::PlaybackMemory memory(sink);
    memory.change(stateAt(svc_test::kQuietVolumeDb), svc_test::kFirstChangeMs);
    const std::uint32_t due =
        svc_test::kFirstChangeMs + svc::kPlaybackWriteDelayMs;
    memory.tick(due);
    memory.tick(due + 1);
    memory.tick(due + svc::kPlaybackWriteDelayMs - 1);
    EXPECT_EQ(sink.attempts, 1);
    memory.tick(due + svc::kPlaybackWriteDelayMs);
    EXPECT_EQ(sink.attempts, 2);
    EXPECT_TRUE(sink.saved.has_value());
}

// uses-cert: stamp GOLD CE97-98CB-7548-4826
TEST(PlaybackMemory, ResetBeforeTheWriteKeepsTheLastSavedState)
{
    RecordingSink sink;
    svc::PlaybackMemory memory(sink);
    memory.change(stateAt(svc_test::kQuietVolumeDb), svc_test::kFirstChangeMs);
    const std::uint32_t due =
        svc_test::kFirstChangeMs + svc::kPlaybackWriteDelayMs;
    memory.tick(due);
    memory.change(stateAt(svc_test::kOtherVolumeDb), due);
    svc::PlaybackMemory rebooted(sink);
    rebooted.restore(sink.saved);
    EXPECT_TRUE(rebooted.current() == stateAt(svc_test::kQuietVolumeDb));
}

// uses-cert: stamp GOLD 8A3E-8A5F-E974-61EC
TEST(PlaybackMemory, RestoreWithoutUsableBytesGivesTheDefaults)
{
    RecordingSink sink;
    svc::PlaybackMemory memory(sink);
    for (const auto& stored :
         {std::optional<std::vector<std::uint8_t>>{},
          std::optional<std::vector<std::uint8_t>>{std::in_place}}) {
        memory.change(stateAt(svc_test::kOtherVolumeDb),
                      svc_test::kFirstChangeMs);
        memory.restore(stored);
        EXPECT_TRUE(memory.current() == svc::PlaybackState::defaults());
    }
    memory.tick(svc_test::kFirstChangeMs + svc::kPlaybackWriteDelayMs);
    EXPECT_EQ(sink.attempts, 0);
}

// uses-cert: stamp GOLD CCEA-6E4A-3A77-A348
TEST(PlaybackMemory, RestoreLimitsALoudVolume)
{
    RecordingSink sink;
    svc::PlaybackMemory memory(sink);
    memory.restore(
        svc::PlaybackCodec::encode(stateAt(svc_test::kLoudVolumeDb)));
    EXPECT_TRUE(memory.current() == stateAt(svc::kStartupVolumeMaxDb));
}

}  // namespace
