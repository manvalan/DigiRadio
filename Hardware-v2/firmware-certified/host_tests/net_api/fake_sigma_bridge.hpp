// uses-cert: stamp-file GOLD B26A-3700-E3FB-00D9
/// @file
/// A fake of the SigmaStudio+ bridge service.
#pragma once

#include <expected>
#include <optional>
#include <vector>

#include "dsp/sigma_bridge.hpp"

namespace api_test {

/// Records every opening and closing.
// uses-cert: stamp GOLD F65C-6796-CD96-CF62
class FakeSigmaBridge final : public dsp::ISigmaBridge {
public:
    /// Refusal every opening answers, when set.
    std::optional<dsp::BridgeError> refusal;
    /// Openings asked.
    std::vector<dsp::BridgeOpenRequest> openings;
    /// Closings asked.
    int closings = 0;

    /// Records the opening.
    // uses-cert: stamp GOLD 78DB-671B-53CE-57E6
    std::expected<void, dsp::BridgeError> open(
        const platform::ExplicitCommand&,
        const dsp::BridgeOpenRequest& request) override
    {
        openings.push_back(request);
        if (refusal) {
            return std::unexpected(*refusal);
        }
        return {};
    }

    /// Records the closing.
    // uses-cert: stamp GOLD 2925-AC7F-29B7-0267
    void close(const platform::ExplicitCommand&) override { ++closings; }

    /// A closed bridge.
    // uses-cert: stamp GOLD 6C77-499B-AC2B-B849
    [[nodiscard]] dsp::BridgeStatusView status() const override { return {}; }
};

}  // namespace api_test
