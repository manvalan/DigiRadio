// uses-cert: stamp-file GOLD BCFF-9BEF-2902-6564
/// @file
/// GET /api/dsp/params and PUT /api/dsp/param.
#pragma once

#include "api/command_gate.hpp"
#include "api/dsp_param_access.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// Lists the named cells and writes one. An unknown name is 404
/// unknown_param.
// uses-cert: stamp GOLD 8A6A-24DF-B354-68CA
class DspParamEndpoint final : public boot::IEndpoint {
public:
    /// Serves both routes over the port, which, with the gate, must outlive
    /// the endpoint.
    // uses-cert: stamp GOLD DAB9-BD1D-DF8F-970E
    DspParamEndpoint(IDspParamAccess& port,
                     const ICommandGate& gate) noexcept
        : port_(port), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] boot::HttpResponse read(
        const boot::HttpRequest& request) const;
    [[nodiscard]] boot::HttpResponse write(const boot::HttpRequest& request);

    IDspParamAccess& port_;
    const ICommandGate& gate_;
};

}  // namespace api
