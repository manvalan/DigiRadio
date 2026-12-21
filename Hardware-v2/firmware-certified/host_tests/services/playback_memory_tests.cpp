// uses-cert: stamp-file GOLD 73EA-3171-4327-DE01
/// @file
/// Tests of the delayed saving of the playback state.

#include <gtest/gtest.h>

#include <cstdint>
#include <expected>
#include <optional>
#include <span>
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

// uses-cert: stamp GOLD 85DE-5374-3273-253E
TEST(PlaybackMemory, AChangeIsSeenAtOnceAndNotWritten)
{
    RecordingSink sink;
    svc::PlaybackMemory memory(sink);
    EXPECT_TRUE(memory.current() == svc::PlaybackState::defaults());
    memory.change(stateAt(svc_test::kQuietVolumeDb), svc_test::kFirstChangeMs);
    EXPECT_TRUE(memory.current() == stateAt(svc_test::kQuietVolumeDb));
    EXPECT_EQ(sink.attempts, 0);
}

}  // namespace
