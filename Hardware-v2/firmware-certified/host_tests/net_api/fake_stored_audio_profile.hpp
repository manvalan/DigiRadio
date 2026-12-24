// uses-cert: stamp-file GOLD E6B4-0FF3-0EA4-2BEA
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
// uses-cert: stamp GOLD 6845-CC40-3C9A-582C
class FakeStoredAudioProfile final : public api::IStoredAudioProfile {
public:
    /// Failure every call answers, when set.
    std::optional<api::PortFailure> failure;
    /// Number of reapplications asked.
    std::size_t reapplications = 0;
    /// Run at every call, when set.
    std::function<void()> onCall;

    /// Counts the call and answers the scripted outcome.
    // uses-cert: stamp GOLD 1240-B949-C77B-AD9F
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
