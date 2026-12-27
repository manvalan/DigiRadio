// uses-cert: stamp-file GOLD 1FAF-EB43-CB58-BAAF
/// @file
/// Audio port that records the calls and answers what the test scripted.
#pragma once

#include <cstddef>
#include <optional>

#include "api/audio_control.hpp"

namespace api_test {

/// What the audio port was asked: how often, and with what.
// uses-cert: stamp GOLD DBAA-9280-B497-2E21
struct AudioCalls {
    /// Number of calls of the query.
    std::size_t reads = 0;
    /// Number of calls of apply.
    std::size_t mutations = 0;
    /// Last profile that was applied.
    std::optional<api::AudioProfileView> applied;

    /// Notes one query.
    // uses-cert: stamp GOLD 4386-AB8D-C781-F10B
    void noteRead() { ++reads; }

    /// Notes an apply command.
    // uses-cert: stamp GOLD 241B-F5B3-589C-A49E
    void note(const api::AudioProfileView &profile)
    {
        ++mutations;
        applied = profile;
    }
};

/// An audio port that counts reads and mutations; with a failure set, every
/// call answers it.
// uses-cert: stamp GOLD 16CB-8BAB-1C0E-724F
class FakeAudioControl final : public api::IAudioControl {
public:
    /// Failure every call answers, when set.
    std::optional<api::PortFailure> failure;
    /// Profile answered by the query.
    api::AudioProfileView current;
    /// The calls made so far; the query is noted too.
    mutable AudioCalls calls;

    /// The scripted profile.
    [[nodiscard]] std::expected<api::AudioProfileView, api::PortFailure>
    // uses-cert: stamp GOLD 8C3F-C033-6D5A-3FDE
    profile() const override
    {
        calls.noteRead();
        if (failure) {
            return std::unexpected(*failure);
        }
        return current;
    }

    /// Records the profile.
    // uses-cert: stamp GOLD A2B7-36FE-FA66-827C
    [[nodiscard]] std::expected<void, api::PortFailure> applyEndingOn(
        const api::AudioProfileView &profile,
        api::SourceAfter /*after*/) override
    {
        calls.note(profile);
        if (failure) {
            return std::unexpected(*failure);
        }
        return {};
    }
};

}  // namespace api_test
