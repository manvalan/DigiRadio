// uses-cert: stamp-file GOLD 1DD7-D8AF-2B19-EB6E
/// @file
/// Audio port that records the calls and answers what the test scripted.
#pragma once

#include <cstddef>
#include <optional>

#include "api/audio_control.hpp"

namespace api_test {

/// What the audio port was asked: how often, and with what.
// uses-cert: stamp GOLD B44F-1BEC-4B6E-75C7
struct AudioCalls {
    /// Number of calls of the query.
    std::size_t reads = 0;
    /// Number of calls of apply.
    std::size_t mutations = 0;
    /// Last profile that was applied.
    std::optional<api::AudioProfileView> applied;

    /// Notes one query.
    // uses-cert: stamp GOLD 4DEC-2C71-80B9-E45D
    void noteRead() { ++reads; }

    /// Notes an apply command.
    // uses-cert: stamp GOLD 6351-B3CE-201F-B7A0
    void note(const api::AudioProfileView &profile)
    {
        ++mutations;
        applied = profile;
    }
};

/// An audio port that counts reads and mutations; with a failure set, every
/// call answers it.
// uses-cert: stamp GOLD 8DA1-FA07-DDAB-7612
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
    // uses-cert: stamp GOLD C378-69B1-9228-107F
    profile() const override
    {
        calls.noteRead();
        if (failure) {
            return std::unexpected(*failure);
        }
        return current;
    }

    /// Records the profile.
    // uses-cert: stamp GOLD 9FEB-0A51-F8C4-F49E
    [[nodiscard]] std::expected<void, api::PortFailure> apply(
        const api::AudioProfileView &profile) override
    {
        calls.note(profile);
        if (failure) {
            return std::unexpected(*failure);
        }
        return {};
    }
};

}  // namespace api_test
