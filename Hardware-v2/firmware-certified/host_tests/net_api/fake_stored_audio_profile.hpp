// uses-cert: stamp-file GOLD 6222-9741-60D9-6372
/// @file
/// Stored audio profile port that counts the calls and answers what the test
/// scripted.
#pragma once

#include <cstddef>
#include <expected>
#include <functional>
#include <optional>

#include "api/stored_audio_profile.hpp"

namespace api_test {

/// A reapplication that succeeds, or answers the failure that was set.
// uses-cert: stamp GOLD E893-1E0C-3739-3305
class FakeStoredAudioProfile final : public api::IStoredAudioProfile {
public:
    /// Failure every call answers, when set.
    std::optional<api::PortFailure> failure;
    /// Number of reapplications asked.
    std::size_t reapplications = 0;
    /// Run at every call, when set.
    std::function<void()> onCall;

    /// Counts the call and answers the scripted outcome.
    // uses-cert: stamp GOLD ED0A-2464-7396-802F
    [[nodiscard]] std::expected<void, api::PortFailure> reapply() override
    {
        if (onCall) {
            onCall();
        }
        ++reapplications;
        if (failure) {
            return std::unexpected(*failure);
        }
        return {};
    }
};

}  // namespace api_test
