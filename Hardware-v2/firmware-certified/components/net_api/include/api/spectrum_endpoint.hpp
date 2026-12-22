// uses-cert: stamp-file GOLD 3A36-9674-F3B1-9698
/// @file
/// The band sweep route of the tuner.
#pragma once

#include "api/command_gate.hpp"
#include "api/spectrum.hpp"
#include "boot/endpoint.hpp"

namespace api {

/// GET and POST /api/tuner/spectrum: a POST only starts the sweep and
/// answers 202, as the legacy firmware; the app then reads it with GET.
/// Errors carry the {"error":...} body of the legacy firmware.
// uses-cert: stamp GOLD 5300-AC1F-5607-DD8A
class SpectrumEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the port, which must outlive the endpoint.
    // uses-cert: stamp GOLD 134E-27CF-3CD7-C637
    SpectrumEndpoint(ISpectrum& port, const ICommandGate& gate) noexcept
        : port_(port), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] boot::HttpResponse read(
        const boot::HttpRequest& request) const;
    [[nodiscard]] boot::HttpResponse start(const boot::HttpRequest& request);

    ISpectrum& port_;
    const ICommandGate& gate_;
};

}  // namespace api
