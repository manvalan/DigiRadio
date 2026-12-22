// uses-cert: stamp-file GOLD 22CB-5940-948A-9A8D
/// @file
/// A fake of the SigmaStudio+ bridge service.
#pragma once

#include <expected>
#include <optional>
#include <vector>

#include "dsp/sigma_bridge.hpp"

namespace api_test {

/// Records every opening and closing.
// uses-cert: stamp GOLD 3523-2A1E-422A-FB2A
class FakeSigmaBridge final : public dsp::ISigmaBridge {
public:
    /// Refusal every opening answers, when set.
    std::optional<dsp::BridgeError> refusal;
    /// Openings asked.
    std::vector<dsp::BridgeOpenRequest> openings;
    /// Closings asked.
    int closings = 0;

    /// Records the opening.
    // uses-cert: stamp GOLD 0238-C0E1-B581-94EB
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
    // uses-cert: stamp GOLD B576-ECC2-BF70-6D6E
    void close(const platform::ExplicitCommand&) override { ++closings; }

    /// A closed bridge.
    // uses-cert: stamp GOLD 5C20-5525-9C2D-3C21
    [[nodiscard]] dsp::BridgeStatusView status() const override { return {}; }
};

}  // namespace api_test
