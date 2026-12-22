// uses-cert: stamp-file GOLD AAD3-4C07-F2EE-E0D1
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
// uses-cert: stamp GOLD 3F53-BB59-B2EB-43BD
class FakeLastStation final : public svc::ILastStation {
public:
    /// Failure every call answers, when set.
    std::optional<svc::PlaybackError> failure;
    /// The targets asked to be remembered, in order.
    std::vector<svc::TuneTarget> remembered;
    /// Run at every call, when set.
    std::function<void()> onCall;

    /// Keeps the target and answers the scripted outcome.
    // uses-cert: stamp GOLD F499-DB5B-894A-A69F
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
