// uses-cert: stamp-file GOLD 2A3C-D515-C744-08F7
/// @file
/// Stored audio profile port that counts the calls and answers what the test
/// scripted.
#pragma once

#include <cstddef>
#include <expected>
#include <optional>

#include "api/stored_audio_profile.hpp"

namespace api_test {

/// A reapplication that succeeds, or answers the failure that was set.
// uses-cert: stamp GOLD 4DE9-5A39-81F2-B5B0
class FakeStoredAudioProfile final : public api::IStoredAudioProfile {
public:
    /// Failure every call answers, when set.
    std::optional<api::PortFailure> failure;
    /// Number of reapplications asked.
    std::size_t reapplications = 0;

    /// Counts the call and answers the scripted outcome.
    // uses-cert: stamp GOLD 5189-985F-7B02-D729
    [[nodiscard]] std::expected<void, api::PortFailure> reapply() override
    {
        ++reapplications;
        if (failure) {
            return std::unexpected(*failure);
        }
        return {};
    }
};

}  // namespace api_test
