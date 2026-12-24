// uses-cert: stamp-file GOLD AA5A-4365-6C3E-3D14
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
// uses-cert: stamp GOLD 055E-17E8-4DCB-05D1
class SpectrumEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the port, which must outlive the endpoint.
    // uses-cert: stamp GOLD D3C7-17EF-2587-3D16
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
