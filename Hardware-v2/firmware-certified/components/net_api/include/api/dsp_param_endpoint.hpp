// uses-cert: stamp-file GOLD 499B-562D-122A-4461
/// @file
/// GET /api/dsp/params and PUT /api/dsp/param.
#pragma once

#include "api/command_gate.hpp"
#include "api/dsp_param_access.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// Lists the named cells and writes one. An unknown name is 404
/// unknown_param.
// uses-cert: stamp GOLD 1FD6-EF2A-E869-610E
class DspParamEndpoint final : public boot::IEndpoint {
public:
    /// Serves both routes over the port, which, with the gate, must outlive
    /// the endpoint.
    // uses-cert: stamp GOLD 997D-F30D-1618-8434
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
