// uses-cert: stamp-file GOLD 6B8B-FB90-3D7B-20E4
/// @file
/// Last station port that keeps what it was asked and answers what the test
/// scripted.
#pragma once

#include <expected>
#include <functional>
#include <optional>
#include <vector>

#include "svc/last_station.hpp"

namespace api_test {

/// A memory that succeeds, or answers the failure that was set.
// uses-cert: stamp GOLD 5E49-6671-C288-7165
class FakeLastStation final : public svc::ILastStation {
public:
    /// Failure every call answers, when set.
    std::optional<svc::PlaybackError> failure;
    /// The targets asked to be remembered, in order.
    std::vector<svc::TuneTarget> remembered;
    /// Run at every call, when set.
    std::function<void()> onCall;

    /// Keeps the target and answers the scripted outcome.
    // uses-cert: stamp GOLD BC05-FBF2-E5C8-234D
    [[nodiscard]] std::expected<void, svc::PlaybackError> remember(
        const svc::TuneTarget& target) override
    {
        if (onCall) {
            onCall();
        }
        remembered.push_back(target);
        if (failure) {
            return std::unexpected(*failure);
        }
        return {};
    }
};

}  // namespace api_test
