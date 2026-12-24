// uses-cert: stamp-file GOLD ED61-AFF7-F23C-A00D
/// @file
/// GET and PUT /api/dsp/features.
#pragma once

#include "api/command_gate.hpp"
#include "api/dsp_features.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// Shows the features and applies a partial change as a whole.
// uses-cert: stamp GOLD 7DA6-4BE2-1E21-DCBF
class DspFeaturesEndpoint final : public boot::IEndpoint {
public:
    /// Serves both routes over the port, which, with the gate, must outlive
    /// the endpoint.
    // uses-cert: stamp GOLD 8E16-B0D1-0987-4792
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
