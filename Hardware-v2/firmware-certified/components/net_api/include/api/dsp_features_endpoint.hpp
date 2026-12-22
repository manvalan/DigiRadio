// uses-cert: stamp-file GOLD 2994-8337-14F2-C8C4
/// @file
/// GET and PUT /api/dsp/features.
#pragma once

#include "api/command_gate.hpp"
#include "api/dsp_features.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// Shows the features and applies a partial change as a whole.
// uses-cert: stamp GOLD 0CFD-83D1-34B2-8229
class DspFeaturesEndpoint final : public boot::IEndpoint {
public:
    /// Serves both routes over the port, which, with the gate, must outlive
    /// the endpoint.
    // uses-cert: stamp GOLD 14E6-2379-2AC8-7988
    DspFeaturesEndpoint(IDspFeatures& port, const ICommandGate& gate) noexcept
        : port_(port), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] boot::HttpResponse write(const boot::HttpRequest& request);
    [[nodiscard]] boot::HttpResponse state() const;

    IDspFeatures& port_;
    const ICommandGate& gate_;
};

}  // namespace api
